// uses-cert: stamp-file GOLD 3CDB-2436-DDFE-E32C
/// @file
/// Host tests of the automatic power-on: policy, preset token and control.

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "commands/command_dispatcher.hpp"
#include "fake_analog_preference.hpp"
#include "gate_rig.hpp"
#include "../instant_at.hpp"
#include "person_command.hpp"
#include "power/analog_auto_policy.hpp"
#include "power/analog_control.hpp"
#include "power/power_constants.hpp"
#include "power_test_constants.hpp"

namespace {

using commands::CommandDispatcher;
using commands::PresetReason;
using power_test::command;
using platform::PlatformError;
using power::AutoPreference;
using boot::GuardAction;
using power::PowerOrigin;

/// Time the boot of these tests completes.
constexpr auto kBoot = test_time::at(core::Delay<core::ms>{1});
/// First time the automatic power-on may happen.
constexpr auto kReady = kBoot + power::kAnalogAutoDelay;
/// The shortest step of the clock.
constexpr core::Delay<core::ms> kOneMs{1};

/// Outcome of a start-up that configured the charger.
const platform::PlatformResult<power::StartupReport> kBootOk{
    power::StartupReport{}};
/// Outcome of a start-up whose charger did not answer.
const platform::PlatformResult<power::StartupReport> kBootFailed{
    std::unexpected(PlatformError::Nack)};

/// A policy and a control over the fake domain, with the preference On.
// uses-cert: stamp GOLD 817C-7522-71AB-475A
struct AutoRig {
    // uses-cert: stamp GOLD 826E-BE44-49C5-D9DD
    explicit AutoRig(
        const platform::PlatformResult<power::StartupReport>& boot = kBootOk,
        GuardAction guard = GuardAction::ContinueBoot)
        : policy{{preference, power::ChargeSafety::fromBoot(boot),
                  domain.gate, guard, preset}}
    {
        preference.value = AutoPreference::On;
    }

    /// Marks the end of the boot.
    // uses-cert: stamp GOLD 4F6D-26C2-98D2-9A30
    void finishBoot()
    {
        EXPECT_TRUE(policy.markBootComplete(kBoot).has_value());
    }

    platform_test::FakePowerDomain domain;
    power_test::FakeAnalogPreference preference;
    power::BootPresetLatch preset;
    power::BatteryLatch battery;
    power::AnalogAutoPolicy policy;
    power::AnalogControl control{
        domain.gate, power::ChargeSafety::fromBoot(kBootOk),
        {preference, preset, battery}};
};

/// Whether a control can be asked to power on without a token.
template <typename T>
concept PowersWithoutToken =
    // uses-cert: stamp GOLD 6354-F176-5B14-AF48
    requires(T control, core::Instant<core::ms> now) { control.turnOn(now); }
    // uses-cert: stamp GOLD F6AA-6CF3-C450-03A1
    || requires(T control, core::Instant<core::ms> now) {
        control.turnOn({}, now);
    };

static_assert(!PowersWithoutToken<power::AnalogControl>);

/// Applies the preference for the reason and powers on with the token.
// uses-cert: stamp GOLD 0836-8F99-4F44-C8B1
PowerOrigin originAfter(AutoRig& rig, PresetReason reason)
{
    const auto token =
        CommandDispatcher{}.presetToken(rig.policy, reason, kReady);
    EXPECT_TRUE(token && rig.control.turnOn(*token, kReady));
    return rig.control.state(kReady).lastOrigin;
}

}  // namespace

// uses-cert: stamp GOLD 9BBA-B2F2-563B-5F12
TEST(AnalogAutoPolicy, IsFalseBeforeTheBootIsComplete)
{
    const AutoRig rig;

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
    EXPECT_FALSE(rig.policy.mayAutoEnable(
        kBoot + platform_test::kTurnOf32Bits));
}

// uses-cert: stamp GOLD 8FCF-1435-356B-6E2D
TEST(AnalogAutoPolicy, IsFalseDuringTheDelayAndTrueAfterIt)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady - kOneMs));
    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD A4EC-EB38-1B77-6613
TEST(AnalogAutoPolicy, ALaterMarkKeepsTheFirstTime)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_TRUE(rig.policy.markBootComplete(kReady).has_value());

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 72E6-72E9-9AB4-B188
TEST(AnalogAutoPolicy, AReadingOlderThanTheMarkIsRefused)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot - kOneMs));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot - kOneMs - kOneMs));
}

/// Further back than the delay: a distance is not an elapsed time.
// uses-cert: stamp GOLD 91DD-6BC8-5030-B38E
TEST(AnalogAutoPolicy, AReadingFarOlderThanTheMarkIsRefused)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(
        kBoot - power::kAnalogAutoDelay - kOneMs));
}

// uses-cert: stamp GOLD 44DE-D2C0-920E-D0E3
TEST(AnalogAutoPolicy, StaysAllowedAtAnyLaterReadingOfTheClock)
{
    AutoRig rig;
    rig.finishBoot();

    // One millisecond short of a whole turn of a 32-bit count, then past it.
    EXPECT_TRUE(rig.policy.mayAutoEnable(
        kBoot + platform_test::kTurnOf32Bits - kOneMs));
    EXPECT_TRUE(rig.policy.mayAutoEnable(
        kBoot + platform_test::kTurnOf32Bits + kOneMs));
}

// uses-cert: stamp GOLD 2E35-5BFC-92CB-E961
TEST(AnalogAutoPolicy, IsFalseWithThePreferenceOff)
{
    AutoRig rig;
    rig.finishBoot();
    rig.preference.value = AutoPreference::Off;

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 2F8F-ED55-3750-03AF
TEST(AnalogAutoPolicy, IsFalseWithUnsafeCharge)
{
    AutoRig rig{kBootFailed};
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 0A2E-E86A-3242-A920
TEST(AnalogAutoPolicy, IsFalseWithTheGuardInAlarm)
{
    AutoRig rig{kBootOk, GuardAction::GoToSafe};
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 3CF1-C3FE-9FF8-8DEA
TEST(AnalogAutoPolicy, IsFalseOnlyWhileAnOtaLocksTheGate)
{
    AutoRig rig;
    rig.finishBoot();
    rig.domain.gate.lockForOta();
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));

    rig.domain.gate.unlockAfterOta();

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 1C79-78CD-42E1-43E9
TEST(PresetToken, IsNothingWhenThePolicySaysNo)
{
    AutoRig rig;
    const CommandDispatcher dispatcher;
    for (const auto reason : {PresetReason::Boot, PresetReason::Alarm}) {
        EXPECT_FALSE(dispatcher.presetToken(rig.policy, reason, kReady));
    }
    rig.finishBoot();
    EXPECT_FALSE(
        dispatcher.presetToken(rig.policy, PresetReason::Boot, kBoot));
}

// uses-cert: stamp GOLD D7D9-9A9D-8456-DC53
TEST(PresetToken, NamesItsReason)
{
    AutoRig rig;
    rig.finishBoot();
    const CommandDispatcher dispatcher;

    EXPECT_EQ(dispatcher
                  .presetToken(rig.policy, PresetReason::Boot, kReady)
                  ->source(),
              platform::CommandSource::UserPreset);
    EXPECT_EQ(dispatcher
                  .presetToken(rig.policy, PresetReason::Alarm, kReady)
                  ->source(),
              platform::CommandSource::Alarm);
}

// uses-cert: stamp GOLD DB7F-056D-0A5D-043B
TEST(PresetToken, AskingPowersNothing)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
    EXPECT_TRUE(CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReady));
    EXPECT_EQ(rig.control.state(kReady).state, power::AnalogState::Off);

    EXPECT_TRUE(rig.domain.enable.calls().empty());
}

// uses-cert: stamp GOLD 41E5-010E-AFFF-D4A7
TEST(AnalogOrigin, IsUserPresetAfterTheBoot)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_EQ(originAfter(rig, PresetReason::Boot), PowerOrigin::UserPreset);
}

// uses-cert: stamp GOLD B6C6-55D8-024F-A645
TEST(AnalogOrigin, IsAlarmForAnAlarm)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
}

// uses-cert: stamp GOLD 6E08-26F7-309E-BE4A
TEST(AnalogOrigin, IsKeptByACommandThatPowersNothingNew)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
    const auto person = platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);

    ASSERT_TRUE(rig.control.turnOn(person, kReady).has_value());
    EXPECT_EQ(rig.control.state(kReady).lastOrigin, PowerOrigin::Alarm);
    ASSERT_TRUE(rig.control.turnOff(person).has_value());
    ASSERT_TRUE(rig.control.turnOn(person, kReady).has_value());

    EXPECT_EQ(rig.control.state(kReady).lastOrigin, PowerOrigin::Command);
}

// uses-cert: stamp GOLD CA8B-ED1D-6161-FE3D
TEST(AnalogOrigin, StatusReportsThePreferenceAndTheNames)
{
    const AutoRig rig;

    const auto status = rig.control.state(kReady);

    EXPECT_EQ(status.lastOrigin, PowerOrigin::None);
    EXPECT_EQ(status.autoPreference, AutoPreference::On);
    EXPECT_STREQ(power::textOf(PowerOrigin::None), "none");
    EXPECT_STREQ(power::textOf(PowerOrigin::Command), "command");
    EXPECT_STREQ(power::textOf(PowerOrigin::UserPreset), "user_preset");
    EXPECT_STREQ(power::textOf(PowerOrigin::Alarm), "alarm");
    EXPECT_STREQ(power::textOf(AutoPreference::Off), "off");
    EXPECT_STREQ(power::textOf(AutoPreference::On), "on");
}

// uses-cert: stamp GOLD 8B15-6168-87A5-7A69
TEST(BootPreset, APersonsOffDuringTheBootCancelsIt)
{
    AutoRig rig;
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
    EXPECT_FALSE(CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReady));
}

// uses-cert: stamp GOLD E5F7-7937-A16A-BD9C
TEST(BootPreset, ATokenTakenBeforeTheOffIsRefused)
{
    AutoRig rig;
    rig.finishBoot();
    const auto token = CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReady);
    ASSERT_TRUE(token && rig.control.turnOff(command()));

    const auto answer = rig.control.turnOn(*token, kReady);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(rig.control.state(kReady).lastRefusal,
              power::Refusal::PresetSpent);
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD 3C22-B48C-C110-E9CF
TEST(BootPreset, ActsOnlyOncePerBoot)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_EQ(originAfter(rig, PresetReason::Boot), PowerOrigin::UserPreset);

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 7899-6B95-ECCE-2E60
TEST(BootPreset, AlarmsStillPowerOnAfterAPersonsOff)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());

    EXPECT_TRUE(rig.policy.mayAlarmEnable(kReady));
    EXPECT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
}

// uses-cert: stamp GOLD 4207-8086-4C3B-4ED1
TEST(BootPreset, APersonMayStillPowerOnAfterTheOff)
{
    AutoRig rig;
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());

    EXPECT_TRUE(rig.control.turnOn(command(), kReady).has_value());
}

// uses-cert: stamp GOLD 38C5-594F-8D2B-8E20
TEST(BootPreset, APresetThatFailsMayBeTriedAgain)
{
    AutoRig rig;
    rig.finishBoot();
    rig.domain.enable.failNext(PlatformError::Driver);
    const auto token = CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReady);
    ASSERT_TRUE(token.has_value());
    ASSERT_FALSE(rig.control.turnOn(*token, kReady).has_value());

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}
