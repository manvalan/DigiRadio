// uses-cert: stamp-file GOLD FE1A-A56D-8677-8F48
/// @file
/// Tests of the time of Rome.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "local_time_values.hpp"
#include "svc/rome_time.hpp"

namespace {

using namespace svc_test;
using svc::RomeTime;

// uses-cert: stamp GOLD C78F-64A5-E696-DC39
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

// uses-cert: stamp GOLD 68B3-BA06-24BF-EFC5
TEST(RomeTime, TheEpochIsAThursdayAtOne)
{
    EXPECT_EQ(RomeTime::fromUtc(kEpoch), localAt(kThursday, 1, 0));
}

// uses-cert: stamp GOLD 29F9-0D26-6C18-D7C1
TEST(RomeTime, TheClockJumpsAndRepeatsAtTheChanges)
{
    EXPECT_EQ(RomeTime::fromUtc(kLastWinterSecond2026),
              localAt(kSunday, 1, kLastMinute));
    EXPECT_EQ(RomeTime::fromUtc(kFirstSummerSecond2026),
              localAt(kSunday, kThreeOClock, 0));
    EXPECT_EQ(RomeTime::fromUtc(kLastSummerSecond2026),
              localAt(kSunday, 2, kLastMinute));
    EXPECT_EQ(RomeTime::fromUtc(kFirstWinterSecond2026),
              localAt(kSunday, 2, 0));
}

// uses-cert: stamp GOLD E7A4-BF15-1095-CDFD
TEST(RomeTime, TheWeekWrapsAtLocalMidnight)
{
    EXPECT_EQ(RomeTime::fromUtc(kLastSundaySecond),
              localAt(kSunday, kLastHour, kLastMinute));
    EXPECT_EQ(RomeTime::fromUtc(kFirstMondaySecond),
              localAt(kMonday, 0, 0));
    EXPECT_EQ(RomeTime::fromUtc(kSummerMidnight),
              localAt(kWednesday, 0, 0));
}

// uses-cert: stamp GOLD 9D7F-FE17-55C6-5355
TEST(RomeTime, KnowsTheLeapDay)
{
    EXPECT_EQ(RomeTime::fromUtc(kLeapDayNoon),
              localAt(kTuesday, kThirteen, 0));
}

}  // namespace
