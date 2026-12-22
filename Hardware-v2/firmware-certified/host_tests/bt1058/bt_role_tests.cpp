// uses-cert: stamp-file GOLD 2888-9CE8-512F-9C8A
/// @file
/// The role of the module on each firmware, over a fake module.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt_event.hpp"
#include "bt1058/bt_module_firmware.hpp"
#include "bt1058/bt_settings_reconciler.hpp"
#include "bt_module_model.hpp"

namespace {

using bt1058::KnownFirmware;
using bt1058::ModuleFirmware;
using bt1058::ReconcileAction;
using bt1058::ReconcileFailure;
using bt1058::UnknownFirmware;
using bt1058_test::Firmware;
using bt1058_test::Memory;
using bt1058_test::ModelSettings;
using bt1058_test::ModuleModel;
using bt1058_test::Roles;

constexpr std::string_view kProfileSet = bt1058::kAtProfileSetSource;
constexpr std::string_view kModeSet = "AT+MODCFG=1\r\n";
constexpr std::string_view kReboot = "AT+REBOOT\r\n";

/// A reconciler in conversation with a fake module.
// uses-cert: stamp GOLD 0592-FE55-AE70-3619
class RoleFixture : public ::testing::Test {
protected:
    bt1058::BtSettingsReconciler reconciler_;
    std::vector<std::string> sent_;

    // uses-cert: stamp GOLD D614-F9A2-DD24-82F9
    void runRound(ModuleModel& module, const ModuleFirmware& firmware)
    {
        reconciler_.begin(firmware);
        while (reconciler_.action() == ReconcileAction::Send) {
            sent_.emplace_back(reconciler_.lineToSend());
            reconciler_.markSent();
            bt1058_test::Replies replies;
            module.take(sent_.back(), replies);
            for (const std::string& reply : replies) {
                reconciler_.onEvent(bt1058::parseBtLine(reply));
            }
        }
    }

    // uses-cert: stamp GOLD D835-5802-CA55-F9B9
    auto count(std::string_view line) const
    {
        return std::ranges::count(sent_, line);
    }

    // uses-cert: stamp GOLD 7042-DF14-92D4-3F98
    auto writes() const
    {
        return std::ranges::count_if(sent_, [](const std::string& line) {
            return line.find('=') != std::string::npos || line == kReboot;
        });
    }

    // uses-cert: stamp GOLD 6100-16EB-75FA-3E96
    void expectUnsupported() const
    {
        EXPECT_EQ(reconciler_.action(), ReconcileAction::Failed);
        EXPECT_EQ(reconciler_.failure(), ReconcileFailure::RoleUnsupported);
    }
};

/// A module with these settings and this firmware.
// uses-cert: stamp GOLD 9992-5BC5-B509-6CA0
ModuleModel module(Firmware firmware,
                   ModelSettings settings = bt1058_test::rightSettings(),
                   Memory memory = Memory::Keeps)
{
    return ModuleModel(std::move(settings), memory, std::move(firmware));
}

/// V2.1.0: MODCFG, never PROFILE.
// uses-cert: stamp GOLD F99F-5F00-EFC0-9C4D
TEST_F(RoleFixture, V210SetsTheRoleWithModcfg)
{
    auto model = module(bt1058_test::v210(), bt1058_test::wrongSettings());
    runRound(model, KnownFirmware::V2_1_0);
    runRound(model, KnownFirmware::V2_1_0);
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(count(kModeSet), 1);
    EXPECT_EQ(count("AT+PROFILE\r\n"), 0);
}

/// V2.1.2: PROFILE, which takes effect with AT+REBOOT, without MODCFG.
// uses-cert: stamp GOLD DFC5-7B80-854C-A557
TEST_F(RoleFixture, V212SetsTheRoleWithProfileAndOneReboot)
{
    auto model = module(bt1058_test::v212());
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);
    EXPECT_EQ(sent_.back(), kReboot);
    EXPECT_EQ(count(kProfileSet), 1);
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(writes(), 2);
    EXPECT_EQ(count("AT+MODCFG\r\n"), 0);
}

/// The module reads 339 after 343 was written: that is a source, on this
/// power-up and on the next one.
// uses-cert: stamp GOLD 8351-884D-75D8-9B8E
TEST_F(RoleFixture, ASourceReadBackIsNotWrittenAgain)
{
    auto model = module(bt1058_test::v212());
    runRound(model, KnownFirmware::V2_1_2);
    runRound(model, KnownFirmware::V2_1_2);
    reconciler_.newPowerUp();
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(model.profile(), bt1058_test::sourceProfile());
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(count(kProfileSet), 1);
}

/// Settings already right: nothing is written, on every firmware.
// uses-cert: stamp GOLD F120-F612-13F2-3E8A
TEST_F(RoleFixture, RightSettingsAreNeverWritten)
{
    Firmware source = bt1058_test::v212();
    source.profile = bt1058_test::sourceProfile();
    auto newer = module(source);
    runRound(newer, KnownFirmware::V2_1_2);
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    auto unknown = module(bt1058_test::v900(Roles::Modcfg));
    runRound(unknown, UnknownFirmware{"V9.0.0"});
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(writes(), 0);
}

/// PROFILE and the other settings share one reboot, as on board 3.
// uses-cert: stamp GOLD 9061-C831-8242-1C3B
TEST_F(RoleFixture, ProfileAndTheOtherSettingsShareTheReboot)
{
    auto model = module(bt1058_test::v212(), {"1", "0", "0"});
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(count("AT+I2SCFG=35\r\n"), 1);
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(count(kProfileSet), 1);
    EXPECT_EQ(count(kReboot), 1);
}

/// Unknown: MODCFG refused, PROFILE taken.
// uses-cert: stamp GOLD 49F6-7674-14F7-473E
TEST_F(RoleFixture, UnknownFallsBackToProfile)
{
    auto model = module(bt1058_test::v900(Roles::Profile));
    runRound(model, UnknownFirmware{"V9.0.0"});
    runRound(model, UnknownFirmware{"V9.0.0"});
    EXPECT_EQ(reconciler_.action(), ReconcileAction::Done);
    EXPECT_EQ(sent_.front(), "AT+MODCFG\r\n");
    EXPECT_EQ(model.profile(), bt1058_test::sourceProfile());
}

/// No role command: AUXCFG and I2SCFG are still set, and it is declared.
// uses-cert: stamp GOLD E883-B8A5-9442-BE2E
TEST_F(RoleFixture, WithoutARoleTheOtherSettingsAreStillSet)
{
    auto model = module(bt1058_test::v900(Roles::Neither), {"0", "0", "0"});
    runRound(model, UnknownFirmware{});
    EXPECT_EQ(reconciler_.action(), ReconcileAction::AwaitRestart);
    EXPECT_EQ(count("AT+AUXCFG=3\r\n"), 1);
    EXPECT_EQ(count("AT+I2SCFG=35\r\n"), 1);
    runRound(model, UnknownFirmware{});
    expectUnsupported();
    EXPECT_EQ(count(kReboot), 1);
}

/// A refused write of the role owes no reboot.
// uses-cert: stamp GOLD 7C16-1436-EB23-0887
TEST_F(RoleFixture, ARefusedRoleWriteOwesNoReboot)
{
    reconciler_.begin(KnownFirmware::V2_1_2);
    reconciler_.markSent();
    reconciler_.onEvent(bt1058::parseBtLine("+PROFILE=171"));
    reconciler_.onEvent(bt1058::parseBtLine("OK"));
    reconciler_.markSent();
    reconciler_.onEvent(bt1058::parseBtLine("ERROR"));
    EXPECT_EQ(reconciler_.lineToSend(), "AT+AUXCFG\r\n");
}

/// A role that does not persist is written once for each power-up.
// uses-cert: stamp GOLD B5D1-BFAF-7F87-0C51
TEST_F(RoleFixture, AProfileThatDoesNotPersistIsNotWrittenAgain)
{
    auto model = module(bt1058_test::v212(), bt1058_test::rightSettings(),
                        Memory::Forgets);
    runRound(model, KnownFirmware::V2_1_2);
    runRound(model, KnownFirmware::V2_1_2);
    runRound(model, KnownFirmware::V2_1_2);
    expectUnsupported();
    EXPECT_EQ(count(kProfileSet), 1);
    reconciler_.newPowerUp();
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(count(kProfileSet), 2);
}

/// A PROFILE query closed by OK alone, or by an empty value: no write, the
/// other settings are still asked.
// uses-cert: stamp GOLD 7840-DD91-CABE-F138
TEST_F(RoleFixture, AProfileWithoutAValueIsNeverWritten)
{
    for (const char* reply : {"OK", "+PROFILE="}) {
        reconciler_.newPowerUp();
        reconciler_.begin(KnownFirmware::V2_1_2);
        reconciler_.markSent();
        reconciler_.onEvent(bt1058::parseBtLine(reply));
        EXPECT_EQ(reconciler_.lineToSend(), "AT+AUXCFG\r\n") << reply;
    }
}

/// A PROFILE query never answered: no write either.
// uses-cert: stamp GOLD CF57-5144-EF61-C32D
TEST_F(RoleFixture, ASilentProfileQueryIsNeverWritten)
{
    reconciler_.begin(KnownFirmware::V2_1_2);
    reconciler_.markSent();
    reconciler_.onTimeout();
    EXPECT_EQ(reconciler_.lineToSend(), "AT+AUXCFG\r\n");
}

/// The write went out and a later setting failed before the reboot: the next
/// round does not write again, it reboots and reads.
// uses-cert: stamp GOLD 8914-72B0-E31E-3F05
TEST_F(RoleFixture, AProfileWrittenBeforeAFailedRoundIsNotWrittenTwice)
{
    reconciler_.begin(KnownFirmware::V2_1_2);
    for (const char* reply : {"+PROFILE=171", "OK", "OK"}) {
        reconciler_.markSent();
        reconciler_.onEvent(bt1058::parseBtLine(reply));
    }
    reconciler_.markSent();
    reconciler_.onTimeout();
    auto model = module(bt1058_test::v212());
    runRound(model, KnownFirmware::V2_1_2);
    EXPECT_EQ(count(kProfileSet), 0);
    EXPECT_EQ(sent_.back(), kReboot);
}

}  // namespace
