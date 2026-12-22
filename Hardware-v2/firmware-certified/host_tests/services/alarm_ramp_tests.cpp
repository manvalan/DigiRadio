// uses-cert: stamp-file GOLD E91D-B5A5-7F01-D6BD
/// @file
/// Tests of the volume of the wake-up fade-in.
#include <gtest/gtest.h>

#include "alarm_test_constants.hpp"
#include "svc/alarm_ramp.hpp"

namespace {

using namespace alarm_test;
using svc::rampLevel;

// uses-cert: stamp GOLD E148-AB41-669C-3D7C
TEST(AlarmRamp, GoesLinearlyFromTheStartToTheTarget)
{
    EXPECT_EQ(rampLevel(kTargetDb, core::Delay<core::ms>{0}, kRamp),
              kRampStartDb);
    EXPECT_EQ(rampLevel(kTargetDb, kHalfRampMs, kRamp), kHalfRampDb);
    EXPECT_EQ(rampLevel(kTargetDb, kRampMs - core::Delay<core::ms>{1}, kRamp),
              kLastStepDb);
    EXPECT_EQ(rampLevel(kTargetDb, kRampMs, kRamp), kTargetDb);
}

// uses-cert: stamp GOLD CE6F-C66A-CF6A-E0B3
TEST(AlarmRamp, StaysAtTheTargetAfterTheEnd)
{
    EXPECT_EQ(rampLevel(kTargetDb, kLongestMs, kRamp), kTargetDb);
}

// uses-cert: stamp GOLD 4594-0D90-ADED-3A51
TEST(AlarmRamp, NeverGoesDownNorAboveTheTarget)
{
    core::VolumeLevel previous = kRampStartDb;
    for (core::Delay<core::ms> at{0}; at <= kRampMs; at = at + kRampStepMs) {
        const core::VolumeLevel now = rampLevel(kFullVolume, at, kRamp);
        EXPECT_GE(now, previous);
        EXPECT_LE(now, kFullVolume);
        previous = now;
    }
}

// uses-cert: stamp GOLD FBDF-17FB-AE5E-5B34
TEST(AlarmRamp, IsAtTheTargetAtOnceWithoutARamp)
{
    EXPECT_EQ(rampLevel(kTargetDb, core::Delay<core::ms>{0}, kNoRamp),
              kTargetDb);
}

// uses-cert: stamp GOLD C276-5B81-FC76-5EE6
TEST(AlarmRamp, IsAtTheTargetAtOnceWhenItIsBelowTheStart)
{
    const core::Delay<core::ms> start{0};
    EXPECT_EQ(rampLevel(kBelowStartDb, start, kRamp), kBelowStartDb);
    EXPECT_EQ(rampLevel(kRampStartDb, start, kRamp), kRampStartDb);
}

// uses-cert: stamp GOLD 4A03-4595-8A5E-CEF3
TEST(AlarmRamp, DoesNotOverflowOnTheLongestRamp)
{
    EXPECT_EQ(rampLevel(kFullVolume, kLongestRampLastMs, kLongestRamp),
              kOneBelowFull);
}

// uses-cert: stamp GOLD 6588-A77F-C249-2E3B
TEST(AlarmRamp, ReachesTheLoudestVolume)
{
    EXPECT_EQ(rampLevel(kLoudestTarget, kRampMs, kRamp), kLoudestTarget);
    EXPECT_LE(rampLevel(kLoudestTarget, kRampMs - kRampStepMs, kRamp),
              kLoudestTarget);
}

}  // namespace
