// uses-cert: stamp-file GOLD 8200-7218-9F87-0471
/// @file
/// Tests of the local calendar of the alarms.
#include <gtest/gtest.h>

#include "alarm_journal_test_constants.hpp"
#include "svc/alarm_local_time.hpp"

namespace {

using namespace alarm_test;

/// Monday 2027-01-04 at 07:00.
// uses-cert: stamp GOLD A7EB-072E-5432-D0FB
svc::LocalStamp mondaySeven()
{
    return svc::LocalStamp::of(svc::LocalDay{kMondayDay},
                               svc::HourOfDay::fixed(kSeven),
                               svc::MinuteOfHour::fixed(0));
}

// uses-cert: stamp GOLD 41C9-8A2D-5EAC-4541
TEST(AlarmLocalTime, TakesTheWeekdayFromTheDay)
{
    EXPECT_EQ(mondaySeven().time().weekday, svc::Weekday::Monday);
}

// uses-cert: stamp GOLD 0B0E-7288-EBCD-F5E3
TEST(AlarmLocalTime, CountsMinutesOfTheLocalCalendar)
{
    EXPECT_EQ(svc::localMinuteOf(mondaySeven()),
              svc::LocalMinute{core::Delay<svc::minute>{kMondaySeven}});
}

// uses-cert: stamp GOLD 78AC-B721-AD46-4F1D
TEST(AlarmLocalTime, GivesTheStampOfAMinuteBack)
{
    EXPECT_EQ(
        svc::localStampOf(svc::localMinuteOf(mondaySeven())),
        mondaySeven());
}

}  // namespace
