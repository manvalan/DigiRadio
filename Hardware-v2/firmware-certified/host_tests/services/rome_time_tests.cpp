// uses-cert: stamp-file GOLD FC27-F73B-DA41-3FD4
/// @file
/// Tests of the time of Rome.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "svc/rome_time.hpp"

namespace {

using namespace svc_test;
using svc::RomeTime;

// uses-cert: stamp GOLD BD6D-37D2-F02D-EA35
TEST(RomeTime, SummerTimeFollowsTheLastSundays)
{
    EXPECT_FALSE(RomeTime::isSummer(kEpoch));
    EXPECT_FALSE(RomeTime::isSummer(kLastWinterSecond2026));
    EXPECT_TRUE(RomeTime::isSummer(kFirstSummerSecond2026));
    EXPECT_TRUE(RomeTime::isSummer(kLastSummerSecond2026));
    EXPECT_FALSE(RomeTime::isSummer(kFirstWinterSecond2026));
    EXPECT_FALSE(RomeTime::isSummer(kLastWinterSecond2027));
    EXPECT_TRUE(RomeTime::isSummer(kFirstSummerSecond2027));
}

}  // namespace
