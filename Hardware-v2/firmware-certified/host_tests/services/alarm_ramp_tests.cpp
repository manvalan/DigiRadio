// uses-cert: stamp-file GOLD C5EA-DBD4-010A-2B87
/// @file
/// Tests of the volume of the wake-up fade-in.
#include <gtest/gtest.h>

#include "alarm_test_constants.hpp"
#include "svc/alarm_ramp.hpp"

namespace {

using namespace alarm_test;
using svc::rampLevel;

// uses-cert: stamp GOLD 6473-A472-BECA-06DF
TEST(AlarmRamp, GoesLinearlyFromTheStartToTheTarget)
{
    EXPECT_EQ(rampLevel(kTargetDb, core::Delay<core::ms>{0}, kRamp),
              kRampStartDb);
    EXPECT_EQ(rampLevel(kTargetDb, kHalfRampMs, kRamp), kHalfRampDb);
    EXPECT_EQ(rampLevel(kTargetDb, kRampMs - core::Delay<core::ms>{1}, kRamp),
              kLastStepDb);
    EXPECT_EQ(rampLevel(kTargetDb, kRampMs, kRamp), kTargetDb);
}

// uses-cert: stamp GOLD ED67-37E3-7703-97A0
TEST(AlarmRamp, StaysAtTheTargetAfterTheEnd)
{
    EXPECT_EQ(rampLevel(kTargetDb, kLongestMs, kRamp), kTargetDb);
}

// uses-cert: stamp GOLD 018A-DD3D-CE92-71D5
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

// uses-cert: stamp GOLD 864F-014B-E4CA-E616
TEST(AlarmRamp, IsAtTheTargetAtOnceWithoutARamp)
{
    EXPECT_EQ(rampLevel(kTargetDb, core::Delay<core::ms>{0}, kNoRamp),
              kTargetDb);
}

// uses-cert: stamp GOLD C65E-7840-5647-0759
TEST(AlarmRamp, IsAtTheTargetAtOnceWhenItIsBelowTheStart)
{
    const core::Delay<core::ms> start{0};
    EXPECT_EQ(rampLevel(kBelowStartDb, start, kRamp), kBelowStartDb);
    EXPECT_EQ(rampLevel(kRampStartDb, start, kRamp), kRampStartDb);
}

// uses-cert: stamp GOLD AC69-8EDA-F467-E533
TEST(AlarmRamp, DoesNotOverflowOnTheLongestRamp)
{
    EXPECT_EQ(rampLevel(kFullVolume, kLongestRampLastMs, kLongestRamp),
              kOneBelowFull);
}

// uses-cert: stamp GOLD 7C18-3162-6534-DF40
TEST(AlarmRamp, ReachesTheLoudestVolume)
{
    EXPECT_EQ(rampLevel(kLoudestTarget, kRampMs, kRamp), kLoudestTarget);
    EXPECT_LE(rampLevel(kLoudestTarget, kRampMs - kRampStepMs, kRamp),
              kLoudestTarget);
}

}  // namespace
