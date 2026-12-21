// uses-cert: stamp-file GOLD 283D-A774-0F75-0EF9
/// @file
/// Tests of the time of Rome.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "svc/rome_time.hpp"

namespace {

using namespace svc_test;
using svc::LocalTime;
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

// uses-cert: stamp GOLD B6B8-A79A-ABD1-1B1A
TEST(RomeTime, TheEpochIsAThursdayAtOne)
{
    EXPECT_EQ(RomeTime::fromUtc(kEpoch), (LocalTime{kThursday, 1, 0}));
}

// uses-cert: stamp GOLD C41F-9F58-4494-FF80
TEST(RomeTime, TheClockJumpsAndRepeatsAtTheChanges)
{
    EXPECT_EQ(RomeTime::fromUtc(kLastWinterSecond2026),
              (LocalTime{kSunday, 1, kLastMinute}));
    EXPECT_EQ(RomeTime::fromUtc(kFirstSummerSecond2026),
              (LocalTime{kSunday, kThreeOClock, 0}));
    EXPECT_EQ(RomeTime::fromUtc(kLastSummerSecond2026),
              (LocalTime{kSunday, 2, kLastMinute}));
    EXPECT_EQ(RomeTime::fromUtc(kFirstWinterSecond2026),
              (LocalTime{kSunday, 2, 0}));
}

// uses-cert: stamp GOLD 045A-722C-084B-FD5D
TEST(RomeTime, TheWeekWrapsAtLocalMidnight)
{
    EXPECT_EQ(RomeTime::fromUtc(kLastSundaySecond),
              (LocalTime{kSunday, kLastHour, kLastMinute}));
    EXPECT_EQ(RomeTime::fromUtc(kFirstMondaySecond),
              (LocalTime{kMonday, 0, 0}));
    EXPECT_EQ(RomeTime::fromUtc(kSummerMidnight),
              (LocalTime{kWednesday, 0, 0}));
}

// uses-cert: stamp GOLD 2F3C-02BE-8651-2DA8
TEST(RomeTime, KnowsTheLeapDay)
{
    EXPECT_EQ(RomeTime::fromUtc(kLeapDayNoon),
              (LocalTime{kTuesday, kThirteen, 0}));
}

}  // namespace
