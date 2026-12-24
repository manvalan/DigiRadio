// uses-cert: stamp-file GOLD 8015-6636-A284-8818
/// @file
/// Host tests of when a critical battery switches the board off.

#include <gtest/gtest.h>

#include "battery_test_constants.hpp"
#include "power/shutdown_policy.hpp"
#include "power_chapter_test_constants.hpp"
#include "shutdown_test_constants.hpp"

namespace {

using power::BatteryState;
using power::ShutdownGate;
using power::ShutdownVerdict;
using power_test::kStart;

/// One round of the rig.
constexpr core::Delay<core::ms> kSecond = power_test::kOneSecond;

/// A policy given the same round every second from kStart until the time.
// uses-cert: stamp GOLD 037C-AFBB-6757-0ECC
power::ShutdownPolicy steady(BatteryState state, ShutdownGate gate,
                             core::Delay<core::ms> until)
{
    power::ShutdownPolicy policy;
    for (auto now = kStart; now <= kStart + until; now = now + kSecond) {
        policy.observe(state, gate, now);
    }
    return policy;
}

}  // namespace

// uses-cert: stamp GOLD 9F76-75F3-5A92-B253
TEST(ShutdownPolicy, SwitchesOffAfterSixtySecondsOfCritical)
{
    const auto early = steady(BatteryState::Critical, ShutdownGate::Open,
                              power_test::kJustBeforeGrace);
    EXPECT_EQ(early.verdict(kStart + power_test::kJustBeforeGrace),
              ShutdownVerdict::Wait);
    const auto due = steady(BatteryState::Critical, ShutdownGate::Open,
                            power_test::kGrace);
    EXPECT_EQ(due.verdict(kStart + power_test::kGrace),
              ShutdownVerdict::ShutDown);
}

// uses-cert: stamp GOLD F23E-28BC-D190-9FC3
TEST(ShutdownPolicy, NeverSwitchesOffWithoutACriticalReading)
{
    for (const auto state :
         {BatteryState::Unknown, BatteryState::Normal, BatteryState::Low}) {
        const auto policy = steady(state, ShutdownGate::Open,
                                   power_test::kAfterTrialGuard);
        EXPECT_EQ(policy.verdict(kStart + power_test::kAfterTrialGuard),
                  ShutdownVerdict::Wait);
    }
}

// uses-cert: stamp GOLD 3BC4-88BD-548E-FFA3
TEST(ShutdownPolicy, NeverSwitchesOffWhileTheGateIsClosed)
{
    const auto policy = steady(BatteryState::Critical, ShutdownGate::Closed,
                               power_test::kAfterTrialGuard);
    EXPECT_EQ(policy.verdict(kStart + power_test::kAfterTrialGuard),
              ShutdownVerdict::Wait);
}

// uses-cert: stamp GOLD 368B-A2E7-95FF-5AB2
TEST(ShutdownPolicy, ABreakStartsTheWaitAgain)
{
    power::ShutdownPolicy policy;
    policy.observe(BatteryState::Critical, ShutdownGate::Open, kStart);
    const auto broken = kStart + power_test::kJustBeforeGrace;
    policy.observe(BatteryState::Unknown, ShutdownGate::Open, broken);
    policy.observe(BatteryState::Critical, ShutdownGate::Open,
                   broken + kSecond);
    EXPECT_EQ(policy.verdict(kStart + power_test::kGrace + kSecond),
              ShutdownVerdict::Wait);
    policy.observe(BatteryState::Critical, ShutdownGate::Closed,
                   broken + power_test::kGrace);
    EXPECT_EQ(policy.verdict(broken + power_test::kGrace + kSecond),
              ShutdownVerdict::Wait);
}

// uses-cert: stamp GOLD 9823-0422-C022-D01A
TEST(ShutdownPolicy, AClockThatWentBackStartsTheWaitAgain)
{
    power::ShutdownPolicy policy;
    const auto late = kStart + power_test::kGrace;
    policy.observe(BatteryState::Critical, ShutdownGate::Open, late);
    policy.observe(BatteryState::Critical, ShutdownGate::Open, kStart);
    EXPECT_EQ(policy.verdict(kStart + power_test::kJustBeforeGrace),
              ShutdownVerdict::Wait);
    EXPECT_EQ(policy.verdict(late), ShutdownVerdict::ShutDown);
}
