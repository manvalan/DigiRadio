// uses-cert: stamp-file GOLD 36BE-D4FC-E91E-562B
/// @file
/// Tests of the token that powers the domain on for an active alarm.

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "../power_core/fake_auto_policy.hpp"
#include "commands/command_dispatcher.hpp"

namespace {

using commands::CommandDispatcher;

/// Time of the requests of these tests.
constexpr auto kNow = test_time::at(core::Delay<core::ms>{0});

}  // namespace

// uses-cert: stamp GOLD 1FC6-E1E6-EFA3-9FF3
TEST(AlarmPowerToken, IsNothingWhenThePolicyRefusesTheAlarm)
{
    power_test::FakeAutoPolicy policy;
    policy.autoEnable = true;
    policy.alarmEnable = true;

    EXPECT_FALSE(CommandDispatcher{}.alarmPowerToken(policy, kNow));
}

// uses-cert: stamp GOLD F3D9-41AE-0F32-8FF6
TEST(AlarmPowerToken, ComesFromTheAlarmWithoutThePreference)
{
    power_test::FakeAutoPolicy policy;
    policy.alarmPowerOn = true;

    const auto token = CommandDispatcher{}.alarmPowerToken(policy, kNow);

    ASSERT_TRUE(token);
    EXPECT_EQ(token->source(), platform::CommandSource::Alarm);
}
