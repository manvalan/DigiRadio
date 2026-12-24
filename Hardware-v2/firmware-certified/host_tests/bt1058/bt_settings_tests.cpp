// uses-cert: stamp-file GOLD 5D3B-678E-2AF6-28E2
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
// uses-cert: stamp GOLD 968F-149B-E33E-603F
struct ModuleValues {
    /// Value of MODCFG.
    std::string mode = "1";
    /// Value of AUXCFG.
    std::string aux = "3";
    /// Value of I2SCFG.
    std::string i2s = "35";
};

/// Fixture: a reconciler and a module that answers what it is asked.
// uses-cert: stamp GOLD 0213-5224-F66D-8E48
class SettingsFixture : public ::testing::Test {
protected:
    bt1058::BtSettingsReconciler reconciler_;
    ModuleValues values_;
    Lines sent_;

    /// Gives one line of the module to the reconciler.
    // uses-cert: stamp GOLD A08A-1ACE-B6A8-99AB
    void hear(std::string_view line)
    {
        reconciler_.onEvent(parseBtLine(line));
    }

    /// Writes the pending line down and marks it sent.
    // uses-cert: stamp GOLD A6AF-1B73-4FCB-AFCB
    void send()
    {
        sent_.push_back(reconciler_.lineToSend());
        reconciler_.markSent();
    }

    /// Answers a query as the module does: the value, then OK.
    // uses-cert: stamp GOLD FD2E-229B-A874-2D5E
    void report(std::string_view key, const std::string& value)
    {
        hear("+" + std::string(key) + "=" + value);
        hear("OK");
    }

    /// Answers the last line sent, taking the value of a set.
    // uses-cert: stamp GOLD 9927-471C-5E46-EAC6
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
    // uses-cert: stamp GOLD D34E-CA95-064E-B03B
    void runRound()
    {
        reconciler_.begin();
        while (reconciler_.action() == ReconcileAction::Send) {
            send();
            answer();
        }
    }

    /// How many times the reboot line was sent.
    // uses-cert: stamp GOLD 4FF2-1631-484B-22DB
    std::ptrdiff_t reboots() const
    {
        return std::ranges::count(sent_, atLine(BtAtCommand::Reboot));
    }

    /// Goes up to the wait for the confirmation of the AUXCFG set.
    // uses-cert: stamp GOLD D0C3-E86D-EA3B-1022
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
    // uses-cert: stamp GOLD 0449-6C02-C259-D72E
    void expectFailure(ReconcileFailure reason) const
    {
        EXPECT_EQ(reconciler_.action(), ReconcileAction::Failed);
        EXPECT_EQ(reconciler_.failure(), reason);
        EXPECT_TRUE(reconciler_.lineToSend().empty());
    }
};

}  // namespace

/// Settings already right: three queries, nothing written, no reboot.
// uses-cert: stamp GOLD 239D-4A68-4CBE-E942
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
// uses-cert: stamp GOLD E208-F721-669F-D97E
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
// uses-cert: stamp GOLD 09FB-D3DF-5E2E-59C7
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
// uses-cert: stamp GOLD 00EE-00E0-0D48-5576
TEST_F(SettingsFixture, ARefusedSetFailsWithoutReboot)
{
    reachAuxSet();

    hear("ERROR");

    expectFailure(ReconcileFailure::Refused);
    EXPECT_EQ(reboots(), 0);
}

/// A refused reboot is a refusal too.
// uses-cert: stamp GOLD 5C46-094D-9EF5-AC44
TEST_F(SettingsFixture, ARefusedRebootFails)
{
    values_.aux = "1";
    runRound();

    hear("ERROR");

    expectFailure(ReconcileFailure::Refused);
}

/// No answer to a query in time.
// uses-cert: stamp GOLD 88A5-38B9-8B27-2049
TEST_F(SettingsFixture, ATimeoutWhileAwaitingAReplyFails)
{
    reconciler_.begin();
    send();

    reconciler_.onTimeout();

    expectFailure(ReconcileFailure::NoAnswer);
}

/// The module not coming back from the reboot is no answer as well.
// uses-cert: stamp GOLD 6C33-BF54-713E-A758
TEST_F(SettingsFixture, ATimeoutWhileAwaitingTheRestartFails)
{
    values_.aux = "1";
    runRound();

    reconciler_.onTimeout();

    expectFailure(ReconcileFailure::NoAnswer);
}

/// A timeout when nothing is awaited changes nothing.
// uses-cert: stamp GOLD 9B04-71D5-8E0D-0983
TEST_F(SettingsFixture, ATimeoutAfterDoneIsIgnored)
{
    runRound();

    reconciler_.onTimeout();

    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
}

/// Values lost across the reboot: failure, no write and no second reboot.
// uses-cert: stamp GOLD 7D53-F7E2-83E3-BE41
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
// uses-cert: stamp GOLD DE21-7FE6-2872-917A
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
// uses-cert: stamp GOLD 282A-2FA6-5776-CEFA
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
// uses-cert: stamp GOLD F9D6-23CB-C0CA-726E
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
// uses-cert: stamp GOLD 19DE-DA43-043F-47EC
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
// uses-cert: stamp GOLD 7C19-5795-17EE-A2D8
TEST_F(SettingsFixture, OkConfirmsASet)
{
    reachAuxSet();

    hear("OK");

    EXPECT_EQ(reconciler_.lineToSend(), atLine(BtAtCommand::I2sGet));
}

/// The new value of the key confirms a set, another one does not.
// uses-cert: stamp GOLD D9CD-4E8B-6BFE-5E20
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
// uses-cert: stamp GOLD 91D5-F6C9-1327-C002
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
// uses-cert: stamp GOLD 9C30-4856-268D-BE84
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
