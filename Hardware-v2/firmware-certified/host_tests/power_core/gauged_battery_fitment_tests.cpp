// uses-cert: stamp-file GOLD 5EBA-8181-DD57-197D
/// @file
/// Host tests of the refusal of a battery on a board without a gauge.

#include <gtest/gtest.h>

#include "fake_battery_fitment.hpp"
#include "person_command.hpp"
#include "power/gauged_battery_fitment.hpp"
#include "power/power_constants.hpp"

namespace {

using platform::PlatformError;
using power::BatteryFitted;
using power::GaugeAtStart;
using power::GaugePresence;
using power::GaugedBatteryFitment;

const core::Instant<core::ms> kAfterTheWindow{power::kGaugeStartWindow};

/// A store behind the guard, with a gauge that has not been read yet.
// uses-cert: stamp GOLD 7CA4-4660-8A12-94B6
struct GuardRig {
    power_test::FakeBatteryFitment store;
    GaugeAtStart gauge;
    GaugedBatteryFitment guard{store, gauge};
};

// uses-cert: stamp GOLD 838F-6B80-8BFE-7F27
TEST(GaugedBatteryFitment, RefusesYesWithoutAGauge)
{
    GuardRig rig;
    rig.gauge.observe(GaugePresence::Absent, kAfterTheWindow);
    const auto answer = rig.guard.set(power_test::command(),
                                      BatteryFitted::Yes);
    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::GaugeAbsent);
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD 180A-E618-02BC-8CBE
TEST(GaugedBatteryFitment, RefusesYesWhileTheGaugeIsAwaited)
{
    GuardRig rig;
    const auto answer = rig.guard.set(power_test::command(),
                                      BatteryFitted::Yes);
    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::GaugeAbsent);
}

// uses-cert: stamp GOLD F055-B20E-4F6D-E1D7
TEST(GaugedBatteryFitment, ReadsNoWhileNeverSeen)
{
    GuardRig rig;
    rig.store.value = BatteryFitted::Yes;
    EXPECT_EQ(rig.guard.fitted(), BatteryFitted::No);
    rig.gauge.observe(GaugePresence::Absent, kAfterTheWindow);
    EXPECT_EQ(rig.guard.fitted(), BatteryFitted::No);
    EXPECT_EQ(rig.store.value, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD 60C5-36C2-06E1-B55D
TEST(GaugedBatteryFitment, PassesNoThrough)
{
    GuardRig rig;
    rig.store.value = BatteryFitted::Yes;
    rig.gauge.observe(GaugePresence::Absent, kAfterTheWindow);
    ASSERT_TRUE(rig.guard.set(power_test::command(), BatteryFitted::No));
    EXPECT_EQ(rig.store.value, BatteryFitted::No);
}

// uses-cert: stamp GOLD 7C85-E6AE-1143-10F2
TEST(GaugedBatteryFitment, FollowsTheStoreOnceTheGaugeAnswered)
{
    GuardRig rig;
    rig.gauge.observe(GaugePresence::Present, kAfterTheWindow);
    ASSERT_TRUE(rig.guard.set(power_test::command(), BatteryFitted::Yes));
    EXPECT_EQ(rig.store.value, BatteryFitted::Yes);
    EXPECT_EQ(rig.guard.fitted(), BatteryFitted::Yes);
}

}  // namespace
