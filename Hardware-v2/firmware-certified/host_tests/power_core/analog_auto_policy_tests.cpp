// uses-cert: stamp-file GOLD 9A65-A8CA-22D6-F77B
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
#include "alarm_power_test_constants.hpp"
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
// uses-cert: stamp GOLD F11E-20E6-5A48-42E7
struct AutoRig {
    // uses-cert: stamp GOLD B0FA-8168-18C3-AB25
    explicit AutoRig(
        const platform::PlatformResult<power::StartupReport>& boot = kBootOk,
        GuardAction guard = GuardAction::ContinueBoot)
        : policy{{preference, power::ChargeSafety::fromBoot(boot),
                  domain.gate, guard, preset, battery}}
    {
        preference.value = AutoPreference::On;
    }

    /// Marks the end of the boot.
    // uses-cert: stamp GOLD 1C03-97B1-30E0-EE20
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
    // uses-cert: stamp GOLD ACD6-3111-6A59-CEEF
    requires(T control, core::Instant<core::ms> now) { control.turnOn(now); }
    // uses-cert: stamp GOLD 0AA9-AAF4-F197-6E14
    || requires(T control, core::Instant<core::ms> now) {
        control.turnOn({}, now);
    };

static_assert(!PowersWithoutToken<power::AnalogControl>);

/// Applies the preference for the reason and powers on with the token.
// uses-cert: stamp GOLD 005C-8A4E-C666-7B89
PowerOrigin originAfter(AutoRig& rig, PresetReason reason)
{
    const auto token =
        CommandDispatcher{}.presetToken(rig.policy, reason, kReady);
    EXPECT_TRUE(token && rig.control.turnOn(*token, kReady));
    return rig.control.state(kReady).lastOrigin;
}

}  // namespace

// uses-cert: stamp GOLD B785-5078-2BD5-5068
TEST(AnalogAutoPolicy, IsFalseBeforeTheBootIsComplete)
{
    const AutoRig rig;

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
    EXPECT_FALSE(rig.policy.mayAutoEnable(
        kBoot + platform_test::kTurnOf32Bits));
}

// uses-cert: stamp GOLD D852-80B1-A472-95CA
TEST(AnalogAutoPolicy, IsFalseDuringTheDelayAndTrueAfterIt)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady - kOneMs));
    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 33ED-FECE-4F91-8B7D
TEST(AnalogAutoPolicy, ALaterMarkKeepsTheFirstTime)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_TRUE(rig.policy.markBootComplete(kReady).has_value());

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD D46D-E159-2EAA-AE89
TEST(AnalogAutoPolicy, AReadingOlderThanTheMarkIsRefused)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot - kOneMs));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kBoot - kOneMs - kOneMs));
}

/// Further back than the delay: a distance is not an elapsed time.
// uses-cert: stamp GOLD 0954-B604-542F-4882
TEST(AnalogAutoPolicy, AReadingFarOlderThanTheMarkIsRefused)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(
        kBoot - power::kAnalogAutoDelay - kOneMs));
}

// uses-cert: stamp GOLD 371F-40DD-8971-CC6C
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

// uses-cert: stamp GOLD 69C9-064F-29B8-C8CA
TEST(AnalogAutoPolicy, IsFalseWithThePreferenceOff)
{
    AutoRig rig;
    rig.finishBoot();
    rig.preference.value = AutoPreference::Off;

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 519A-9B85-1EBD-45A5
TEST(AnalogAutoPolicy, IsFalseWithUnsafeCharge)
{
    AutoRig rig{kBootFailed};
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 38B2-8321-C120-F7F5
TEST(AnalogAutoPolicy, IsFalseWithTheGuardInAlarm)
{
    AutoRig rig{kBootOk, GuardAction::GoToSafe};
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 7466-F2DF-96DC-A386
TEST(AnalogAutoPolicy, IsFalseOnlyWhileAnOtaLocksTheGate)
{
    AutoRig rig;
    rig.finishBoot();
    rig.domain.gate.lockForOta();
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));

    rig.domain.gate.unlockAfterOta();

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD 476A-CFFD-7708-DF82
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

// uses-cert: stamp GOLD 6DDF-BD88-4EE8-4CD8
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

// uses-cert: stamp GOLD FAAE-B39B-E12A-8811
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

// uses-cert: stamp GOLD FED1-C0CB-77F3-0133
TEST(AnalogOrigin, IsUserPresetAfterTheBoot)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_EQ(originAfter(rig, PresetReason::Boot), PowerOrigin::UserPreset);
}

// uses-cert: stamp GOLD B0B9-8FB2-CDDF-3709
TEST(AnalogOrigin, IsAlarmForAnAlarm)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
}

// uses-cert: stamp GOLD AEF3-5F7C-22D8-CE1E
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

// uses-cert: stamp GOLD 26AD-496E-67F2-EC7E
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

// uses-cert: stamp GOLD 9BD7-FCC4-0A32-03D0
TEST(BootPreset, APersonsOffDuringTheBootCancelsIt)
{
    AutoRig rig;
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
    EXPECT_FALSE(CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReady));
}

// uses-cert: stamp GOLD D2CB-9794-423F-1CDF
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

// uses-cert: stamp GOLD 294F-B708-AEE9-9C16
TEST(BootPreset, ActsOnlyOncePerBoot)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_EQ(originAfter(rig, PresetReason::Boot), PowerOrigin::UserPreset);

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReady));
}

// uses-cert: stamp GOLD F1FB-3E8D-CCE3-7D60
TEST(BootPreset, AlarmsStillPowerOnAfterAPersonsOff)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());

    EXPECT_TRUE(rig.policy.mayAlarmEnable(kReady));
    EXPECT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
}

// uses-cert: stamp GOLD E16C-451A-FFD4-BBC2
TEST(BootPreset, APersonMayStillPowerOnAfterTheOff)
{
    AutoRig rig;
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());

    EXPECT_TRUE(rig.control.turnOn(command(), kReady).has_value());
}

// uses-cert: stamp GOLD 0AF2-095E-D4DB-B6CE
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

namespace {

/// The conditions of the power-on of an alarm, one bit of a row each.
enum class AlarmInput : unsigned { Delay, Charge, NoOta, Guard, Battery };

/// Whether the row meets the condition.
// uses-cert: stamp GOLD BD7A-3CC7-5EEE-BBD0
bool meets(unsigned row, AlarmInput input)
{
    return ((row >> static_cast<unsigned>(input)) & 1U) != 0U;
}

/// One row of the truth table of mayAlarmPowerOn.
// uses-cert: stamp GOLD 0A35-1541-882B-BD1F
class AlarmPowerTable : public ::testing::TestWithParam<unsigned> {};

}  // namespace

// The preference is Off in every row: an active alarm is the preset of the
// user and does not need it.
// uses-cert: stamp GOLD 71D8-58A2-257E-7CFF
TEST_P(AlarmPowerTable, IsTrueOnlyWhenEveryConditionIsMet)
{
    const unsigned row = GetParam();
    AutoRig rig{meets(row, AlarmInput::Charge) ? kBootOk : kBootFailed,
                meets(row, AlarmInput::Guard) ? GuardAction::ContinueBoot
                                               : GuardAction::GoToSafe};
    rig.preference.value = AutoPreference::Off;
    rig.finishBoot();
    if (!meets(row, AlarmInput::NoOta)) {
        rig.domain.gate.lockForOta();
    }
    rig.battery.note(meets(row, AlarmInput::Battery)
                         ? power::BatteryState::Normal
                         : power::BatteryState::Low);
    const auto at = meets(row, AlarmInput::Delay) ? kReady : kReady - kOneMs;

    EXPECT_EQ(rig.policy.mayAlarmPowerOn(at),
              row == power_test::kAlarmPowerAllMet);
}

INSTANTIATE_TEST_SUITE_P(EveryRow, AlarmPowerTable,
                         ::testing::Range(0U, power_test::kAlarmPowerRows));

// uses-cert: stamp GOLD 670C-D79C-5C6C-3227
TEST(AlarmPowerOn, IsFalseBeforeTheBootIsComplete)
{
    AutoRig rig;
    rig.battery.note(power::BatteryState::Normal);

    EXPECT_FALSE(rig.policy.mayAlarmPowerOn(kReady));
}

// uses-cert: stamp GOLD 3EDE-7C08-DFB0-0CDD
TEST(AlarmPowerOn, AnUnknownOrCriticalBatteryRefuses)
{
    AutoRig unknown;
    unknown.finishBoot();
    AutoRig critical;
    critical.finishBoot();
    critical.battery.note(power::BatteryState::Critical);

    EXPECT_FALSE(unknown.policy.mayAlarmPowerOn(kReady));
    EXPECT_FALSE(critical.policy.mayAlarmPowerOn(kReady));
}

// uses-cert: stamp GOLD 95D4-7A47-FECB-B883
TEST(AlarmPowerOn, AnUnreadRoundKeepsALowBatteryRefused)
{
    AutoRig rig;
    rig.finishBoot();
    rig.battery.note(power::BatteryState::Low);
    rig.battery.note(power::BatteryState::Unknown);

    EXPECT_FALSE(rig.policy.mayAlarmPowerOn(kReady));
}

// uses-cert: stamp GOLD 83E5-1784-6E19-A958
TEST(AlarmPowerOn, LeavesTheRuleOfThePreferenceAsItWas)
{
    AutoRig rig;
    rig.finishBoot();
    rig.battery.note(power::BatteryState::Normal);
    rig.preference.value = AutoPreference::Off;

    EXPECT_TRUE(rig.policy.mayAlarmPowerOn(kReady));
    EXPECT_FALSE(rig.policy.mayAlarmEnable(kReady));
}
