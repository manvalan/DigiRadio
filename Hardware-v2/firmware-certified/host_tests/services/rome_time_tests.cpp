// uses-cert: stamp-file GOLD D851-37B2-476A-C5B5
/// @file
/// Tests of the time of Rome.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "local_time_values.hpp"
#include "svc/rome_time.hpp"

namespace {

using namespace svc_test;
using svc::RomeTime;

// uses-cert: stamp GOLD 7F32-0ADB-3CD6-546C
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

// uses-cert: stamp GOLD 90E3-4DCC-A80C-19C1
TEST(RomeTime, TheEpochIsAThursdayAtOne)
{
    EXPECT_EQ(RomeTime::fromUtc(kEpoch), localAt(kThursday, 1, 0));
}

// uses-cert: stamp GOLD 5812-F136-10F0-2DF0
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

// uses-cert: stamp GOLD C996-CFE9-3847-CBE2
TEST(RomeTime, TheWeekWrapsAtLocalMidnight)
{
    EXPECT_EQ(RomeTime::fromUtc(kLastSundaySecond),
              localAt(kSunday, kLastHour, kLastMinute));
    EXPECT_EQ(RomeTime::fromUtc(kFirstMondaySecond),
              localAt(kMonday, 0, 0));
    EXPECT_EQ(RomeTime::fromUtc(kSummerMidnight),
              localAt(kWednesday, 0, 0));
}

// uses-cert: stamp GOLD 385A-C132-D42F-8258
TEST(RomeTime, KnowsTheLeapDay)
{
    EXPECT_EQ(RomeTime::fromUtc(kLeapDayNoon),
              localAt(kTuesday, kThirteen, 0));
}

}  // namespace
