// uses-cert: stamp-file GOLD 563E-8667-8CEB-FFE0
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
// uses-cert: stamp GOLD 7CBD-2565-8092-89C4
class RoleFixture : public ::testing::Test {
protected:
    bt1058::BtSettingsReconciler reconciler_;
    std::vector<std::string> sent_;

    // uses-cert: stamp GOLD 90B3-3D3A-E92D-522B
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

    // uses-cert: stamp GOLD 8E9B-4BBF-1AB7-54D6
    auto count(std::string_view line) const
    {
        return std::ranges::count(sent_, line);
    }

    // uses-cert: stamp GOLD 4F90-920E-5975-3124
    auto writes() const
    {
        return std::ranges::count_if(sent_, [](const std::string& line) {
            return line.find('=') != std::string::npos || line == kReboot;
        });
    }

    // uses-cert: stamp GOLD 3F01-46C6-1785-9387
    void expectUnsupported() const
    {
        EXPECT_EQ(reconciler_.action(), ReconcileAction::Failed);
        EXPECT_EQ(reconciler_.failure(), ReconcileFailure::RoleUnsupported);
    }
};

/// A module with these settings and this firmware.
// uses-cert: stamp GOLD CC3F-D8E7-930D-EE13
ModuleModel module(Firmware firmware,
                   ModelSettings settings = bt1058_test::rightSettings(),
                   Memory memory = Memory::Keeps)
{
    return ModuleModel(std::move(settings), memory, std::move(firmware));
}

/// V2.1.0: MODCFG, never PROFILE.
// uses-cert: stamp GOLD 334F-9360-960D-A307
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
// uses-cert: stamp GOLD 8161-003B-C8D3-5DF5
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
// uses-cert: stamp GOLD 2061-FB28-8221-FAFC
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
// uses-cert: stamp GOLD 8444-843C-A36E-1B0B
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
// uses-cert: stamp GOLD AEE7-5AA3-0FAA-FC64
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
// uses-cert: stamp GOLD 9E09-8FFD-90DC-A5B8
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
// uses-cert: stamp GOLD 7A7B-E7EB-54BB-0972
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
// uses-cert: stamp GOLD 7180-1A34-4369-2763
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
// uses-cert: stamp GOLD A6DC-5724-A059-6063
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
// uses-cert: stamp GOLD 601C-E8CA-DB12-4448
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
// uses-cert: stamp GOLD 89E8-62B5-2BAD-51CA
TEST_F(RoleFixture, ASilentProfileQueryIsNeverWritten)
{
    reconciler_.begin(KnownFirmware::V2_1_2);
    reconciler_.markSent();
    reconciler_.onTimeout();
    EXPECT_EQ(reconciler_.lineToSend(), "AT+AUXCFG\r\n");
}

/// The write went out and a later setting failed before the reboot: the next
/// round does not write again, it reboots and reads.
// uses-cert: stamp GOLD 2C0E-373F-8090-359F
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
