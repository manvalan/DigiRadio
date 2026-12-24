// uses-cert: stamp-file GOLD 5503-3F25-FE0F-443F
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
// uses-cert: stamp GOLD 740B-0882-760B-CA6B
class FakeAnalogControl final : public power::IAnalogControl {
public:
    // uses-cert: stamp GOLD DD5A-56DD-C1ED-BC9B
    platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> /*now*/) override
    {
        ++ons;
        source = command.source();
        return {};
    }

    // uses-cert: stamp GOLD 1637-97C1-E506-FFD5
    platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        ++offs;
        source = command.source();
        return {};
    }

    // uses-cert: stamp GOLD CB9A-C09F-9DB8-6DFE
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

}  // namespace

// uses-cert: stamp GOLD 35B9-25D8-4688-B954
TEST(CommandDispatcher, GivesATokenExactlyWhenTheTableAllows)
{
    const CommandDispatcher dispatcher;
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        const auto id = static_cast<CommandId>(index);
        for (const Channel channel : {Channel::Http, Channel::Ble}) {
            EXPECT_EQ(dispatcher.token(id, channel).has_value(),
                      commands::allows(id, channel)
                          == commands::Verdict::Allowed);
        }
    }
}

// uses-cert: stamp GOLD 4B6B-8A15-6F65-7B40
TEST(CommandDispatcher, TheTokenNamesTheChannel)
{
    const CommandDispatcher dispatcher;

    EXPECT_EQ(dispatcher.token(CommandId::Status, Channel::Http)->source(),
              platform::CommandSource::Http);
    EXPECT_EQ(dispatcher.token(CommandId::Status, Channel::Ble)->source(),
              platform::CommandSource::Ble);
}

// uses-cert: stamp GOLD 5749-B478-7570-0837
TEST(CommandDispatcher, AnalogOnOverHttpTurnsOn)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOn, Channel::Http, control, kNow);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(control.ons, 1);
    EXPECT_EQ(control.offs, 0);
}

// uses-cert: stamp GOLD 7957-34CE-83E8-6B95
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

// uses-cert: stamp GOLD 5E96-315D-6826-98E1
TEST(CommandDispatcher, AnalogOnOverBleIsDeniedWithNoCall)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::AnalogOn, Channel::Ble, control, kNow);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(control.ons + control.offs + control.reads, 0);
}

// uses-cert: stamp GOLD C42B-C6B2-3E1D-474E
TEST(CommandDispatcher, AnotherCommandIsABadArgumentWithNoCall)
{
    FakeAnalogControl control;

    const auto answer = CommandDispatcher{}.handleAnalog(
        CommandId::Status, Channel::Http, control, kNow);

    EXPECT_EQ(answer.error(), PlatformError::BadArgument);
    EXPECT_EQ(control.ons + control.offs + control.reads, 0);
}

// uses-cert: stamp GOLD E788-9889-95A5-1A2A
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
// uses-cert: stamp GOLD DCD9-AA43-A6E5-E353
TEST(CommandDispatcher, AnalogAutoOnOverHttpStoresOn)
{
    power_test::FakeAnalogPreference preference;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogAutoOn, Channel::Http, preference);

    EXPECT_TRUE(answer.has_value());
    EXPECT_EQ(preference.value, power::AutoPreference::On);
}

// uses-cert: stamp GOLD BC3C-B5B3-52D9-C272
TEST(CommandDispatcher, AnalogAutoOnOverBleIsDeniedWithNoCall)
{
    power_test::FakeAnalogPreference preference;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogAutoOn, Channel::Ble, preference);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(preference.writes, 0);
}

// uses-cert: stamp GOLD A1BC-50E7-2EC3-59D6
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

// uses-cert: stamp GOLD 7743-265F-2768-A7E6
TEST(CommandDispatcher, AnotherCommandNeverTouchesThePreference)
{
    power_test::FakeAnalogPreference preference;

    const auto answer = CommandDispatcher{}.handleAnalogAuto(
        CommandId::AnalogOn, Channel::Http, preference);

    EXPECT_EQ(answer.error(), PlatformError::BadArgument);
    EXPECT_EQ(preference.writes, 0);
}

// uses-cert: stamp GOLD F20D-5BE8-B961-823B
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

// uses-cert: stamp GOLD 24D8-8E8C-FD9F-088F
TEST(CommandDispatcher, BatteryFittedOverBleIsDeniedWithNoCall)
{
    power_test::FakeBatteryFitment fitment;

    const auto answer = CommandDispatcher{}.handleBatteryFitted(
        CommandId::BatteryFittedSet, Channel::Ble, fitment,
        power::BatteryFitted::Yes);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(fitment.writes, 0);
}

// uses-cert: stamp GOLD 7575-CED6-205F-CB98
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
// uses-cert: stamp GOLD 77E6-80EF-8C63-3C1F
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
// uses-cert: stamp GOLD 4D1F-48CE-50EE-8104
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
// uses-cert: stamp GOLD 9487-7A7E-06FD-EED9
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

// uses-cert: stamp GOLD 7195-B230-89E6-1099
TEST(CommandDispatcher, AnalogOffWithThePreferenceOffWritesNothing)
{
    power_test::FakeAnalogPreference preference;
    FakeAnalogControl control;

    ASSERT_TRUE(CommandDispatcher{preference}.handleAnalog(
        CommandId::AnalogOff, Channel::Http, control, kNow));

    EXPECT_EQ(preference.writes, 0);
}

// uses-cert: stamp GOLD 4923-E921-0278-D210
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
