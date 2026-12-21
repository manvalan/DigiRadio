// uses-cert: stamp-file GOLD 3FD0-99E5-513B-7347
/// @file
/// Tests of the reconciliation of the BT1058 settings on a fake module.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_settings_reconciler.hpp"

namespace {

using bt1058::atLine;
using bt1058::BtAtCommand;
using bt1058::parseBtLine;
using bt1058::ReconcileAction;
using bt1058::ReconcileFailure;
using Lines = std::vector<std::string_view>;

/// The values the fake module holds, as the text it answers with.
// uses-cert: stamp GOLD 1B5C-8CFD-B872-B0C1
struct ModuleValues {
    /// Value of MODCFG.
    std::string mode = "1";
    /// Value of AUXCFG.
    std::string aux = "3";
    /// Value of I2SCFG.
    std::string i2s = "35";
};

/// Fixture: a reconciler and a module that answers what it is asked.
// uses-cert: stamp GOLD 524C-8C54-5BC9-7D56
class SettingsFixture : public ::testing::Test {
protected:
    bt1058::BtSettingsReconciler reconciler_;
    ModuleValues values_;
    Lines sent_;

    /// Gives one line of the module to the reconciler.
    // uses-cert: stamp GOLD 9368-08D5-88A4-42F2
    void hear(std::string_view line)
    {
        reconciler_.onEvent(parseBtLine(line));
    }

    /// Writes the pending line down and marks it sent.
    // uses-cert: stamp GOLD DD96-F5B5-EC76-DC42
    void send()
    {
        sent_.push_back(reconciler_.lineToSend());
        reconciler_.markSent();
    }

    /// Answers a query as the module does: the value, then OK.
    // uses-cert: stamp GOLD 0F9F-E57A-C66E-8F55
    void report(std::string_view key, const std::string& value)
    {
        hear("+" + std::string(key) + "=" + value);
        hear("OK");
    }

    /// Answers the last line sent, taking the value of a set.
    // uses-cert: stamp GOLD D885-2397-0F4A-5AF2
    void answer()
    {
        const std::string_view line = sent_.back();
        if (line == atLine(BtAtCommand::ModeGet)) {
            report("MODCFG", values_.mode);
        } else if (line == atLine(BtAtCommand::AuxGet)) {
            report("AUXCFG", values_.aux);
        } else if (line == atLine(BtAtCommand::I2sGet)) {
            report("I2SCFG", values_.i2s);
        } else if (line != atLine(BtAtCommand::Reboot)) {
            hear("OK");
        }
    }

    /// Sends and answers until there is nothing left to send.
    // uses-cert: stamp GOLD 3046-E5B7-94B6-CE98
    void runRound()
    {
        reconciler_.begin();
        while (reconciler_.action() == ReconcileAction::Send) {
            send();
            answer();
        }
    }

    /// How many times the reboot line was sent.
    // uses-cert: stamp GOLD D8F1-A677-E57C-E3BE
    std::ptrdiff_t reboots() const
    {
        return std::ranges::count(sent_, atLine(BtAtCommand::Reboot));
    }

    /// Goes up to the wait for the confirmation of the AUXCFG set.
    // uses-cert: stamp GOLD 9995-A2F5-DC7B-5E94
    void reachAuxSet()
    {
        reconciler_.begin();
        send();
        report("MODCFG", values_.mode);
        send();
        report("AUXCFG", "1");
        send();
    }

    /// Checks that the reconciliation failed for the reason.
    // uses-cert: stamp GOLD 353D-8C98-A9BB-A4EC
    void expectFailure(ReconcileFailure reason) const
    {
        EXPECT_EQ(reconciler_.action(), ReconcileAction::Failed);
        EXPECT_EQ(reconciler_.failure(), reason);
        EXPECT_TRUE(reconciler_.lineToSend().empty());
    }
};

}  // namespace

/// Settings already right: three queries, nothing written, no reboot.
// uses-cert: stamp GOLD 84F2-85C2-8F3F-8D89
TEST_F(SettingsFixture, RightSettingsAreOnlyAsked)
{
    runRound();

    EXPECT_EQ(sent_, (Lines{atLine(BtAtCommand::ModeGet),
                            atLine(BtAtCommand::AuxGet),
                            atLine(BtAtCommand::I2sGet)}));
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(reconciler_.failure(), ReconcileFailure::None);
}

/// One wrong setting: one set, one reboot, then the check finds it right.
// uses-cert: stamp GOLD 4F18-E58E-6692-99CA
TEST_F(SettingsFixture, AWrongSettingIsWrittenThenRebooted)
{
    values_.aux = "1";
    runRound();

    EXPECT_EQ(sent_, (Lines{atLine(BtAtCommand::ModeGet),
                            atLine(BtAtCommand::AuxGet),
                            atLine(BtAtCommand::AuxSetI2s),
                            atLine(BtAtCommand::I2sGet),
                            atLine(BtAtCommand::Reboot)}));
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);

    values_.aux = "3";
    runRound();

    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(reboots(), 1);
}

/// Every wrong setting is written with its own line, with one reboot.
// uses-cert: stamp GOLD 6A4C-1B33-EEE3-148A
TEST_F(SettingsFixture, AllWrongSettingsShareOneReboot)
{
    values_ = ModuleValues{"0", "0", "0"};
    runRound();

    EXPECT_EQ(sent_, (Lines{atLine(BtAtCommand::ModeGet),
                            atLine(BtAtCommand::ModeSetSource),
                            atLine(BtAtCommand::AuxGet),
                            atLine(BtAtCommand::AuxSetI2s),
                            atLine(BtAtCommand::I2sGet),
                            atLine(BtAtCommand::I2sSetSlave48k),
                            atLine(BtAtCommand::Reboot)}));
}

/// A refused set ends the reconciliation without a reboot.
// uses-cert: stamp GOLD DE3A-D43E-5BF5-D683
TEST_F(SettingsFixture, ARefusedSetFailsWithoutReboot)
{
    reachAuxSet();

    hear("ERROR");

    expectFailure(ReconcileFailure::Refused);
    EXPECT_EQ(reboots(), 0);
}

/// A refused reboot is a refusal too.
// uses-cert: stamp GOLD 3395-EF7B-EFCF-1DE1
TEST_F(SettingsFixture, ARefusedRebootFails)
{
    values_.aux = "1";
    runRound();

    hear("ERROR");

    expectFailure(ReconcileFailure::Refused);
}

/// No answer to a query in time.
// uses-cert: stamp GOLD 980D-28F7-F009-ABA0
TEST_F(SettingsFixture, ATimeoutWhileAwaitingAReplyFails)
{
    reconciler_.begin();
    send();

    reconciler_.onTimeout();

    expectFailure(ReconcileFailure::NoAnswer);
}

/// The module not coming back from the reboot is no answer as well.
// uses-cert: stamp GOLD 8668-A23F-5FD3-EC78
TEST_F(SettingsFixture, ATimeoutWhileAwaitingTheRestartFails)
{
    values_.aux = "1";
    runRound();

    reconciler_.onTimeout();

    expectFailure(ReconcileFailure::NoAnswer);
}

/// A timeout when nothing is awaited changes nothing.
// uses-cert: stamp GOLD 0761-D536-86C7-1107
TEST_F(SettingsFixture, ATimeoutAfterDoneIsIgnored)
{
    runRound();

    reconciler_.onTimeout();

    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
}

/// Values lost across the reboot: failure, no write and no second reboot.
// uses-cert: stamp GOLD 629B-48AF-A76D-8129
TEST_F(SettingsFixture, ValuesLostAfterTheRebootDoNotRebootAgain)
{
    values_.aux = "1";
    runRound();
    const std::size_t before = sent_.size();

    runRound();

    expectFailure(ReconcileFailure::NotPersisted);
    EXPECT_EQ((Lines{sent_.begin() + before, sent_.end()}),
              (Lines{atLine(BtAtCommand::ModeGet),
                     atLine(BtAtCommand::AuxGet)}));
    runRound();
    EXPECT_EQ(reboots(), 1);
}

/// A new power-up gives the reboot back.
// uses-cert: stamp GOLD A142-B360-AFAF-C5F5
TEST_F(SettingsFixture, ANewPowerUpAllowsOneRebootAgain)
{
    values_.aux = "1";
    runRound();
    runRound();

    reconciler_.newPowerUp();
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);
    EXPECT_EQ(reconciler_.failure(), ReconcileFailure::None);
    runRound();

    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);
    EXPECT_EQ(reboots(), 2);
}

/// Lines that are not the awaited answer neither advance nor fail.
// uses-cert: stamp GOLD 41E3-5953-EEB6-3353
TEST_F(SettingsFixture, UnrelatedLinesAreIgnored)
{
    reconciler_.begin();
    send();

    for (const auto* line : {"+VER=FSC-BT1058", "+DEVSTAT=1", "+AUXCFG=3",
                             "noise", "OK"}) {
        hear(line);
    }

    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitReply);
}

/// The OK closing the query, read before the set is sent, is not of the set.
// uses-cert: stamp GOLD E2E6-967C-9A53-1E61
TEST_F(SettingsFixture, TheOkOfTheQueryDoesNotConfirmTheSet)
{
    reconciler_.begin();
    send();
    hear("+MODCFG=0");
    hear("OK");
    send();

    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitReply);
    hear("OK");

    EXPECT_EQ(reconciler_.lineToSend(), atLine(BtAtCommand::AuxGet));
}

/// A query answered without its OK: the first OK after the set is the set's.
// uses-cert: stamp GOLD BC80-F955-3D34-EE46
TEST_F(SettingsFixture, AQueryWithoutOkLeavesTheOkToTheSet)
{
    reconciler_.begin();
    send();
    hear("+MODCFG=0");
    send();

    hear("OK");

    EXPECT_EQ(reconciler_.action(), ReconcileAction::Send);
    EXPECT_EQ(reconciler_.lineToSend(), atLine(BtAtCommand::AuxGet));
}

/// An OK confirms a set.
// uses-cert: stamp GOLD 3773-BCC1-F24D-C352
TEST_F(SettingsFixture, OkConfirmsASet)
{
    reachAuxSet();

    hear("OK");

    EXPECT_EQ(reconciler_.lineToSend(), atLine(BtAtCommand::I2sGet));
}

/// The new value of the key confirms a set, another one does not.
// uses-cert: stamp GOLD F7D7-8762-429B-98D9
TEST_F(SettingsFixture, TheExpectedValueConfirmsASet)
{
    reachAuxSet();

    hear("+AUXCFG=1");
    hear("+MODCFG=3");
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitReply);
    hear("+AUXCFG=3");

    EXPECT_EQ(reconciler_.lineToSend(), atLine(BtAtCommand::I2sGet));
}

/// There is a line only while the action is Send, and it waits to be sent.
// uses-cert: stamp GOLD 6D71-4771-5184-D904
TEST_F(SettingsFixture, ThereIsALineOnlyToSend)
{
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);
    EXPECT_TRUE(reconciler_.lineToSend().empty());

    reconciler_.begin();
    hear("ERROR");
    EXPECT_EQ(reconciler_.lineToSend(), atLine(BtAtCommand::ModeGet));
    reconciler_.markSent();

    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitReply);
    EXPECT_TRUE(reconciler_.lineToSend().empty());
}

/// A setting written in a round that then failed still owes its reboot: the
/// next round, finding every value right, reboots so that the module applies
/// what was written.
// uses-cert: stamp GOLD 9D22-96C4-491D-F809
TEST_F(SettingsFixture, AWriteBeforeAFailureStillOwesTheReboot)
{
    reachAuxSet();
    hear("OK");
    send();
    reconciler_.onTimeout();
    values_.aux = "3";

    runRound();

    EXPECT_EQ(reboots(), 1);
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);
}
