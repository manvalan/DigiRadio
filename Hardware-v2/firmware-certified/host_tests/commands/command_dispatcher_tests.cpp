// uses-cert: stamp-file GOLD 3B96-073D-3C48-D556
/// @file
/// Host tests of the command dispatcher.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "fake_battery_fitment.hpp"

#include "../power_core/fake_analog_preference.hpp"
#include "commands/command_dispatcher.hpp"
#include "gate_rig.hpp"
#include "power/analog_control.hpp"

namespace {

using commands::Channel;
using commands::CommandDispatcher;
using commands::CommandId;
using platform::PlatformError;

/// Time of the commands of these tests.
constexpr auto kNow = test_time::at(core::Delay<core::ms>{0});

/// The chapter 5 commands, each asked for by a person over HTTP only.
constexpr std::array kDspAndBoardCommands{
    CommandId::DspEepromRead,     CommandId::BoardOptionWrite,
    CommandId::DspEepromWrite,    CommandId::BridgeOpen,
    CommandId::BridgeOpenProgram, CommandId::BridgeClose};

/// Control that only counts what it is asked.
// uses-cert: stamp GOLD 9F1A-7A86-0514-513E
class FakeAnalogControl final : public power::IAnalogControl {
public:
    // uses-cert: stamp GOLD 8F45-6541-BCDD-8221
    platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> /*now*/) override
    {
        ++ons;
        source = command.source();
        return {};
    }

    // uses-cert: stamp GOLD DCDA-E73D-6B5F-35E8
    platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        ++offs;
        source = command.source();
        return {};
    }

    // uses-cert: stamp GOLD 2ED1-40B8-1886-FCE2
    power::AnalogStatus state(core::Instant<core::ms> /*now*/) const override
    {
        ++reads;
        return {power::AnalogState::Off, power::Refusal::None,
                power::PowerOrigin::None, power::AutoPreference::Off};
    }

    int ons{0};
    int offs{0};
    mutable int reads{0};
    platform::CommandSource source{};
};

/// Every command but the two the button gives.
constexpr std::array kNotForTheButton{
    CommandId::Status,           CommandId::Diag,
    CommandId::WifiSet,          CommandId::SafeRestart,
    CommandId::Ota,              CommandId::ConfirmImage,
    CommandId::WriteSlot,        CommandId::EraseNvs,
    CommandId::WriteEeprom,      CommandId::WriteExternalFlash,
    CommandId::RadioRead,        CommandId::RadioControl,
    CommandId::StationsRead,     CommandId::StationsWrite,
    CommandId::AudioRead,        CommandId::AudioWrite,
    CommandId::AnalogAutoOn,     CommandId::AnalogAutoOff,
    CommandId::BatteryFittedSet, CommandId::DspEepromRead,
    CommandId::BoardOptionWrite, CommandId::DspEepromWrite,
    CommandId::BridgeOpen,       CommandId::BridgeOpenProgram,
    CommandId::BridgeClose,      CommandId::NetworkRead,
    CommandId::WifiForget,       CommandId::SystemRead,
    CommandId::PowerControl,     CommandId::TimerRead,
    CommandId::TimerWrite,       CommandId::RadioCalibrate,
    CommandId::DspRead,          CommandId::DspWrite,
    CommandId::BluetoothRead,    CommandId::BluetoothControl,
    CommandId::ClockRead,        CommandId::ClockWrite,
    CommandId::GrantConfirmConsent, CommandId::BtStatus,
    CommandId::BtPair,           CommandId::FsFormat};

static_assert(kNotForTheButton.size() + 2 == commands::kCommandCount,
              "every command but AnalogOn and AnalogOff");

}  // namespace

// uses-cert: stamp GOLD ECA8-1EDE-A7E9-CBEE
TEST(CommandDispatcher, TheButtonGivesNoOtherCommand)
{
    const CommandDispatcher dispatcher;
    for (const CommandId id : kNotForTheButton) {
        EXPECT_EQ(commands::allows(id, Channel::Button),
                  commands::Verdict::Denied);
        EXPECT_FALSE(dispatcher.token(id, Channel::Button).has_value());
    }
}

// uses-cert: stamp GOLD 14C1-4B0B-92B0-B62D
TEST(CommandDispatcher, TheButtonSwitchesAsAPerson)
{
    const CommandDispatcher dispatcher;
    for (const CommandId id : {CommandId::AnalogOn, CommandId::AnalogOff}) {
        const auto command = dispatcher.token(id, Channel::Button);

        ASSERT_TRUE(command.has_value());
        EXPECT_EQ(command->source(), platform::CommandSource::Button);
        EXPECT_TRUE(platform::isPersonCommand(command->source()));
    }
}

// uses-cert: stamp GOLD 1911-B19E-77E6-EB43
TEST(CommandDispatcher, AnOffFromTheButtonIsRememberedAsOff)
{
    FakeAnalogControl control;
    power_test::FakeAnalogPreference preference;
    preference.value = power::AutoPreference::On;
    const CommandDispatcher dispatcher{preference};

    EXPECT_TRUE(dispatcher.handleAnalog(CommandId::AnalogOff, Channel::Button,
                                        control, kNow));

    EXPECT_EQ(preference.value, power::AutoPreference::Off);
    EXPECT_EQ(preference.source, platform::CommandSource::Button);
}

// uses-cert: stamp GOLD 2F8F-AF06-7C9A-4A74
TEST(CommandDispatcher, GivesATokenExactlyWhenTheTableAllows)
{
    const CommandDispatcher dispatcher;
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        const auto id = static_cast<CommandId>(index);
        for (const Channel channel :
             {Channel::Http, Channel::Ble, Channel::Button}) {
            EXPECT_EQ(dispatcher.token(id, channel).has_value(),
                      commands::allows(id, channel)
                          == commands::Verdict::Allowed);
        }
    }
}

// uses-cert: stamp GOLD 1ED3-02E2-1F55-F4A4
TEST(CommandDispatcher, TheTokenNamesTheChannel)
{
    const CommandDispatcher dispatcher;

    EXPECT_EQ(dispatcher.token(CommandId::Status, Channel::Http)->source(),
              platform::CommandSource::Http);
    EXPECT_EQ(dispatcher.token(CommandId::Status, Channel::Ble)->source(),
              platform::CommandSource::Ble);
}

// uses-cert: stamp GOLD DF92-68BD-E231-5FD5
TEST(CommandDispatcher, AnalogOnOverHttpTurnsOn)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOn, Channel::Http, control, kNow);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(control.ons, 1);
    EXPECT_EQ(control.offs, 0);
}

// uses-cert: stamp GOLD CD49-9C5A-5650-4B00
TEST(CommandDispatcher, AnalogOffOverBleTurnsOff)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOff, Channel::Ble, control, kNow);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(control.offs, 1);
    EXPECT_EQ(control.ons, 0);
    EXPECT_EQ(control.source, platform::CommandSource::Ble);
}

// uses-cert: stamp GOLD 9C10-6371-3405-336D
TEST(CommandDispatcher, AnalogOnOverBleIsDeniedWithNoCall)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOn, Channel::Ble, control, kNow);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(control.ons + control.offs + control.reads, 0);
}

// uses-cert: stamp GOLD 7BC5-C0D7-D66A-520B
TEST(CommandDispatcher, AnotherCommandIsABadArgumentWithNoCall)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::Status, Channel::Http, control, kNow);

    EXPECT_EQ(answer.error(), PlatformError::BadArgument);
    EXPECT_EQ(control.ons + control.offs + control.reads, 0);
}

// uses-cert: stamp GOLD 25E4-A76E-DE7A-03C2
TEST(CommandDispatcher, OnlyAnalogOnPowersTheRealDomain)
{
    platform_test::FakePowerDomain domain;
    const power_test::FakeAnalogPreference preference;
    power::BootPresetLatch preset;
    const power::BatteryLatch battery;
    power::AnalogControl control{
        domain.gate, power::ChargeSafety::fromBoot(power::StartupReport{}),
        {preference, preset, battery}};
    const CommandDispatcher dispatcher;

    ASSERT_TRUE(dispatcher.handleAnalog(
        CommandId::AnalogOff, Channel::Http, control, kNow));
    EXPECT_FALSE(domain.rails.analogEnabled());
    ASSERT_TRUE(dispatcher.handleAnalog(
        CommandId::AnalogOn, Channel::Http, control, kNow));
    EXPECT_TRUE(domain.rails.analogEnabled());
}

// The preference commands reach the preference port, never the domain.
// uses-cert: stamp GOLD 6C3D-B44E-D173-0468
TEST(CommandDispatcher, AnalogAutoOnOverHttpStoresOn)
{
    power_test::FakeAnalogPreference preference;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogAutoOn, Channel::Http, preference);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(preference.value, power::AutoPreference::On);
}

// uses-cert: stamp GOLD 6B32-C17F-40D1-29ED
TEST(CommandDispatcher, AnalogAutoOnOverBleIsDeniedWithNoCall)
{
    power_test::FakeAnalogPreference preference;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogAutoOn, Channel::Ble, preference);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(preference.writes, 0);
}

// uses-cert: stamp GOLD BBC9-B2BA-3F7A-1704
TEST(CommandDispatcher, AnalogAutoOffOverBleStoresOff)
{
    power_test::FakeAnalogPreference preference;
    preference.value = power::AutoPreference::On;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogAutoOff, Channel::Ble, preference);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(preference.value, power::AutoPreference::Off);
    EXPECT_EQ(preference.source, platform::CommandSource::Ble);
}

// uses-cert: stamp GOLD 745A-63D4-CC06-B8A0
TEST(CommandDispatcher, AnotherCommandNeverTouchesThePreference)
{
    power_test::FakeAnalogPreference preference;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogOn, Channel::Http, preference);

    EXPECT_EQ(answer.error(), PlatformError::BadArgument);
    EXPECT_EQ(preference.writes, 0);
}

// uses-cert: stamp GOLD 9520-329F-A7A2-9874
TEST(CommandDispatcher, BatteryFittedOverHttpReachesThePreference)
{
    power_test::FakeBatteryFitment fitment;

    const auto answer = CommandDispatcher{}.handleBatteryFitted(
        CommandId::BatteryFittedSet, Channel::Http, fitment,
        power::BatteryFitted::Yes);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(fitment.value, power::BatteryFitted::Yes);
    EXPECT_EQ(fitment.source, platform::CommandSource::Http);
}

// uses-cert: stamp GOLD 1760-36EF-D657-8B77
TEST(CommandDispatcher, BatteryFittedOverBleIsDeniedWithNoCall)
{
    power_test::FakeBatteryFitment fitment;

    const auto answer = CommandDispatcher{}.handleBatteryFitted(
        CommandId::BatteryFittedSet, Channel::Ble, fitment,
        power::BatteryFitted::Yes);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(fitment.writes, 0);
}

// uses-cert: stamp GOLD 5F39-48EC-DACB-954D
TEST(CommandDispatcher, AnotherCommandNeverTouchesTheBatteryFitted)
{
    power_test::FakeBatteryFitment fitment;

    const auto answer = CommandDispatcher{}.handleBatteryFitted(
        CommandId::AnalogOn, Channel::Http, fitment,
        power::BatteryFitted::Yes);

    EXPECT_EQ(answer.error(), PlatformError::BadArgument);
    EXPECT_EQ(fitment.writes, 0);
}

// Their token is a person's: never a stored preference or an alarm.
// uses-cert: stamp GOLD 40B0-A9FD-7D9C-7FA5
TEST(CommandDispatcher, DspAndBoardCommandsGetAPersonTokenOverHttpOnly)
{
    const CommandDispatcher dispatcher;
    for (const CommandId id : kDspAndBoardCommands) {
        const auto command = dispatcher.token(id, Channel::Http);
        ASSERT_TRUE(command.has_value());
        EXPECT_EQ(command->source(), platform::CommandSource::Http);
        EXPECT_FALSE(dispatcher.token(id, Channel::Ble).has_value());
    }
}

// Not a person's command, so the pending boot preset is not cancelled.
// uses-cert: stamp GOLD 1390-E3FC-3C44-2119
TEST(CommandDispatcher, CutsTheAnalogForTheBatteryOnly)
{
    const CommandDispatcher dispatcher;
    FakeAnalogControl control;
    EXPECT_TRUE(dispatcher.cutAnalogForBattery(control).has_value());
    EXPECT_EQ(control.offs, 1);
    EXPECT_EQ(control.ons, 0);
    EXPECT_EQ(control.source, platform::CommandSource::BatteryGuard);
    EXPECT_FALSE(platform::isPersonCommand(control.source));
}

// A person who switches off stays off at the next start.
// uses-cert: stamp GOLD AE74-A68B-A2AF-5414
TEST(CommandDispatcher, APersonsAnalogOffStoresThePreferenceOff)
{
    power_test::FakeAnalogPreference preference;
    preference.value = power::AutoPreference::On;
    FakeAnalogControl control;

    ASSERT_TRUE(CommandDispatcher{preference}.handleAnalog(
        CommandId::AnalogOff, Channel::Ble, control, kNow));

    EXPECT_EQ(preference.value, power::AutoPreference::Off);
    EXPECT_EQ(preference.source, platform::CommandSource::Ble);
    EXPECT_EQ(preference.writes, 1);
}

// uses-cert: stamp GOLD A803-C39A-7441-5A06
TEST(CommandDispatcher, AnalogOffWithThePreferenceOffWritesNothing)
{
    power_test::FakeAnalogPreference preference;
    FakeAnalogControl control;

    ASSERT_TRUE(CommandDispatcher{preference}.handleAnalog(
        CommandId::AnalogOff, Channel::Http, control, kNow));

    EXPECT_EQ(preference.writes, 0);
}

// uses-cert: stamp GOLD 13E0-3FBF-B2C0-AD27
TEST(CommandDispatcher, OnlyAPersonsOffTouchesThePreference)
{
    power_test::FakeAnalogPreference preference;
    preference.value = power::AutoPreference::On;
    const CommandDispatcher dispatcher{preference};
    FakeAnalogControl control;

    ASSERT_TRUE(dispatcher.handleAnalog(CommandId::AnalogOn, Channel::Http,
                                        control, kNow));
    ASSERT_TRUE(dispatcher.cutAnalogForBattery(control));

    EXPECT_EQ(preference.value, power::AutoPreference::On);
    EXPECT_EQ(preference.writes, 0);
}
