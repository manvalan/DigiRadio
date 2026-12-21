// uses-cert: stamp-file GOLD 0D89-073B-7343-204A
/// @file
/// Host tests of the automatic power-on: policy, preset token and control.

#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "commands/command_dispatcher.hpp"
#include "fake_analog_preference.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "power/analog_auto_policy.hpp"
#include "power/analog_control.hpp"
#include "power/power_constants.hpp"

namespace {

using commands::CommandDispatcher;
using commands::PresetReason;
using power_test::command;
using platform::PlatformError;
using power::AutoPreference;
using boot::GuardAction;
using power::PowerOrigin;

/// Time the boot of these tests completes.
constexpr std::uint32_t kBootMs = 1;
/// First time the automatic power-on may happen.
constexpr auto kDelayMs =
    static_cast<std::uint32_t>(power::kAnalogAutoDelay.value());
constexpr std::uint32_t kReadyMs = kBootMs + kDelayMs;

/// Outcome of a start-up that configured the charger.
const platform::PlatformResult<power::StartupReport> kBootOk{
    power::StartupReport{}};
/// Outcome of a start-up whose charger did not answer.
const platform::PlatformResult<power::StartupReport> kBootFailed{
    std::unexpected(PlatformError::Nack)};

/// A policy and a control over the fake domain, with the preference On.
// uses-cert: stamp GOLD E7F6-6D0B-9C1C-2AA1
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
    // uses-cert: stamp GOLD A056-EDDE-6DB5-E15F
    void finishBoot()
    {
        EXPECT_TRUE(policy.markBootComplete(kBootMs).has_value());
    }

    platform_test::FakePowerDomain domain;
    power_test::FakeAnalogPreference preference;
    power::BootPresetLatch preset;
    power::AnalogAutoPolicy policy;
    power::AnalogControl control{
        domain.gate, power::ChargeSafety::fromBoot(kBootOk),
        {preference, preset}};
};

/// Whether a control can be asked to power on without a token.
template <typename T>
concept PowersWithoutToken =
    // uses-cert: stamp GOLD D0FB-C736-C8C3-B7C5
    requires(T control, std::uint32_t nowMs) { control.turnOn(nowMs); }
    // uses-cert: stamp GOLD 5A78-4A06-29A4-D04E
    || requires(T control, std::uint32_t nowMs) { control.turnOn({}, nowMs); };

static_assert(!PowersWithoutToken<power::AnalogControl>);

/// Applies the preference for the reason and powers on with the token.
// uses-cert: stamp GOLD A75A-6D3D-0E53-A755
PowerOrigin originAfter(AutoRig& rig, PresetReason reason)
{
    const auto token =
        CommandDispatcher{}.presetToken(rig.policy, reason, kReadyMs);
    EXPECT_TRUE(token && rig.control.turnOn(*token, kReadyMs));
    return rig.control.state(kReadyMs).lastOrigin;
}

}  // namespace

// uses-cert: stamp GOLD C999-4D32-9779-BE3E
TEST(AnalogAutoPolicy, IsFalseBeforeTheBootIsComplete)
{
    const AutoRig rig;

    EXPECT_FALSE(rig.policy.mayAutoEnable(0));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));
    EXPECT_FALSE(rig.policy.mayAutoEnable(power::kMaxElapsedMs));
}

// uses-cert: stamp GOLD B79A-631F-E71D-62D5
TEST(AnalogAutoPolicy, IsFalseDuringTheDelayAndTrueAfterIt)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBootMs));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs - 1));
    EXPECT_TRUE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD B33F-C2ED-2034-8CF2
TEST(AnalogAutoPolicy, ALaterMarkKeepsTheFirstTime)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_TRUE(rig.policy.markBootComplete(kReadyMs).has_value());

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD E538-A6BD-4862-6020
TEST(AnalogAutoPolicy, AReadingOlderThanTheMarkIsRefused)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kBootMs - 1));
    EXPECT_FALSE(rig.policy.mayAutoEnable(kBootMs - 2));
}

// uses-cert: stamp GOLD F9B0-6C2B-C0F5-F962
TEST(AnalogAutoPolicy, TheDelayIsMeasuredAcrossTheClockWrap)
{
    AutoRig rig;
    const auto late = std::numeric_limits<std::uint32_t>::max();
    ASSERT_TRUE(rig.policy.markBootComplete(late).has_value());

    EXPECT_FALSE(rig.policy.mayAutoEnable(0));
    EXPECT_TRUE(rig.policy.mayAutoEnable(late + kDelayMs));
}

// uses-cert: stamp GOLD 8AD4-BD19-5269-CAEE
TEST(AnalogAutoPolicy, IsFalseWithThePreferenceOff)
{
    AutoRig rig;
    rig.finishBoot();
    rig.preference.value = AutoPreference::Off;

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD 3661-6A83-BE90-B3F0
TEST(AnalogAutoPolicy, IsFalseWithUnsafeCharge)
{
    AutoRig rig{kBootFailed};
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD 69DE-93C2-6814-1E21
TEST(AnalogAutoPolicy, IsFalseWithTheGuardInAlarm)
{
    AutoRig rig{kBootOk, GuardAction::GoToSafe};
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD FDE7-F738-39CA-4C43
TEST(AnalogAutoPolicy, IsFalseOnlyWhileAnOtaLocksTheGate)
{
    AutoRig rig;
    rig.finishBoot();
    rig.domain.gate.lockForOta();
    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));

    rig.domain.gate.unlockAfterOta();

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD D070-0449-461B-A724
TEST(PresetToken, IsNothingWhenThePolicySaysNo)
{
    AutoRig rig;
    const CommandDispatcher dispatcher;
    for (const auto reason : {PresetReason::Boot, PresetReason::Alarm}) {
        EXPECT_FALSE(dispatcher.presetToken(rig.policy, reason, kReadyMs));
    }
    rig.finishBoot();
    EXPECT_FALSE(
        dispatcher.presetToken(rig.policy, PresetReason::Boot, kBootMs));
}

// uses-cert: stamp GOLD 90D1-5FA9-AEE1-0E75
TEST(PresetToken, NamesItsReason)
{
    AutoRig rig;
    rig.finishBoot();
    const CommandDispatcher dispatcher;

    EXPECT_EQ(dispatcher
                  .presetToken(rig.policy, PresetReason::Boot, kReadyMs)
                  ->source(),
              platform::CommandSource::UserPreset);
    EXPECT_EQ(dispatcher
                  .presetToken(rig.policy, PresetReason::Alarm, kReadyMs)
                  ->source(),
              platform::CommandSource::Alarm);
}

// uses-cert: stamp GOLD FD55-681A-E4B0-38F8
TEST(PresetToken, AskingPowersNothing)
{
    AutoRig rig;
    rig.finishBoot();

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReadyMs));
    EXPECT_TRUE(CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReadyMs));
    EXPECT_EQ(rig.control.state(kReadyMs).state, power::AnalogState::Off);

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

// uses-cert: stamp GOLD 5C1C-9CD6-74E5-7D3C
TEST(AnalogOrigin, IsKeptByACommandThatPowersNothingNew)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
    const auto person = platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Http);

    ASSERT_TRUE(rig.control.turnOn(person, kReadyMs).has_value());
    EXPECT_EQ(rig.control.state(kReadyMs).lastOrigin, PowerOrigin::Alarm);
    ASSERT_TRUE(rig.control.turnOff(person).has_value());
    ASSERT_TRUE(rig.control.turnOn(person, kReadyMs).has_value());

    EXPECT_EQ(rig.control.state(kReadyMs).lastOrigin, PowerOrigin::Command);
}

// uses-cert: stamp GOLD 8820-5248-2ED2-E7A5
TEST(AnalogOrigin, StatusReportsThePreferenceAndTheNames)
{
    const AutoRig rig;

    const auto status = rig.control.state(kReadyMs);

    EXPECT_EQ(status.lastOrigin, PowerOrigin::None);
    EXPECT_EQ(status.autoPreference, AutoPreference::On);
    EXPECT_STREQ(power::textOf(PowerOrigin::None), "none");
    EXPECT_STREQ(power::textOf(PowerOrigin::Command), "command");
    EXPECT_STREQ(power::textOf(PowerOrigin::UserPreset), "user_preset");
    EXPECT_STREQ(power::textOf(PowerOrigin::Alarm), "alarm");
    EXPECT_STREQ(power::textOf(AutoPreference::Off), "off");
    EXPECT_STREQ(power::textOf(AutoPreference::On), "on");
}

// uses-cert: stamp GOLD 762B-8F4D-BC99-3E55
TEST(BootPreset, APersonsOffDuringTheBootCancelsIt)
{
    AutoRig rig;
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());
    rig.finishBoot();

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));
    EXPECT_FALSE(CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReadyMs));
}

// uses-cert: stamp GOLD 622A-78D9-3377-F9B7
TEST(BootPreset, ATokenTakenBeforeTheOffIsRefused)
{
    AutoRig rig;
    rig.finishBoot();
    const auto token = CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReadyMs);
    ASSERT_TRUE(token && rig.control.turnOff(command()));

    const auto answer = rig.control.turnOn(*token, kReadyMs);

    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(rig.control.state(kReadyMs).lastRefusal,
              power::Refusal::PresetSpent);
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD C1EA-02B8-68B8-DB17
TEST(BootPreset, ActsOnlyOncePerBoot)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_EQ(originAfter(rig, PresetReason::Boot), PowerOrigin::UserPreset);

    EXPECT_FALSE(rig.policy.mayAutoEnable(kReadyMs));
}

// uses-cert: stamp GOLD 0880-E565-F36F-25DA
TEST(BootPreset, AlarmsStillPowerOnAfterAPersonsOff)
{
    AutoRig rig;
    rig.finishBoot();
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());

    EXPECT_TRUE(rig.policy.mayAlarmEnable(kReadyMs));
    EXPECT_EQ(originAfter(rig, PresetReason::Alarm), PowerOrigin::Alarm);
}

// uses-cert: stamp GOLD 862A-F2B2-B4DF-0CF2
TEST(BootPreset, APersonMayStillPowerOnAfterTheOff)
{
    AutoRig rig;
    ASSERT_TRUE(rig.control.turnOff(command()).has_value());

    EXPECT_TRUE(rig.control.turnOn(command(), kReadyMs).has_value());
}

// uses-cert: stamp GOLD C878-34BE-0D22-04E8
TEST(BootPreset, APresetThatFailsMayBeTriedAgain)
{
    AutoRig rig;
    rig.finishBoot();
    rig.domain.enable.failNext(PlatformError::Driver);
    const auto token = CommandDispatcher{}.presetToken(
        rig.policy, PresetReason::Boot, kReadyMs);
    ASSERT_TRUE(token.has_value());
    ASSERT_FALSE(rig.control.turnOn(*token, kReadyMs).has_value());

    EXPECT_TRUE(rig.policy.mayAutoEnable(kReadyMs));
}
