// uses-cert: stamp-file GOLD 68A2-A34E-F94F-073E
/// @file
/// Tests of the volume of the wake-up fade-in.
#include <gtest/gtest.h>

#include <cstdint>

#include "alarm_test_constants.hpp"
#include "svc/alarm_ramp.hpp"

namespace {

using namespace alarm_test;
using svc::rampDb;

// uses-cert: stamp GOLD 62AA-3DF9-B4FD-3AD3
TEST(AlarmRamp, GoesLinearlyFromTheStartToTheTarget)
{
    EXPECT_EQ(rampDb(kTargetDb, 0, kRampMs), kRampStartDb);
    EXPECT_EQ(rampDb(kTargetDb, kHalfRampMs, kRampMs), kHalfRampDb);
    EXPECT_EQ(rampDb(kTargetDb, kRampMs - 1, kRampMs), kLastStepDb);
    EXPECT_EQ(rampDb(kTargetDb, kRampMs, kRampMs), kTargetDb);
}

// uses-cert: stamp GOLD BA69-A81D-D768-D959
TEST(AlarmRamp, StaysAtTheTargetAfterTheEnd)
{
    EXPECT_EQ(rampDb(kTargetDb, kLongestMs, kRampMs), kTargetDb);
}

// uses-cert: stamp GOLD 528B-96C6-D13C-E39A
TEST(AlarmRamp, NeverGoesDownNorAboveTheTarget)
{
    int previous = kRampStartDb;
    for (std::uint32_t ms = 0; ms <= kRampMs; ms += kRampStepMs) {
        const int now = rampDb(0, ms, kRampMs);
        EXPECT_GE(now, previous);
        EXPECT_LE(now, 0);
        previous = now;
    }
}

// uses-cert: stamp GOLD 343D-4D2D-E5A8-B878
TEST(AlarmRamp, IsAtTheTargetAtOnceWithoutARamp)
{
    EXPECT_EQ(rampDb(kTargetDb, 0, 0), kTargetDb);
}

// uses-cert: stamp GOLD 8C86-94F8-E93A-E972
TEST(AlarmRamp, IsAtTheTargetAtOnceWhenItIsBelowTheStart)
{
    EXPECT_EQ(rampDb(kBelowStartDb, 0, kRampMs), kBelowStartDb);
    EXPECT_EQ(rampDb(kRampStartDb, 0, kRampMs), kRampStartDb);
}

// uses-cert: stamp GOLD FC59-D1C8-E4FE-0172
TEST(AlarmRamp, DoesNotOverflowOnTheLongestRamp)
{
    EXPECT_EQ(rampDb(0, kLongestMs - 1, kLongestMs), -1);
}

}  // namespace
