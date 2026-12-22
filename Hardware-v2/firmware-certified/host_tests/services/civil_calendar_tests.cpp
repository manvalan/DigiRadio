// uses-cert: stamp-file GOLD B7E1-80B1-EB00-38DC
/// @file
/// Tests of the calendar arithmetic the time of Rome relies on.
#include <gtest/gtest.h>

#include <chrono>

#include "clock_test_constants.hpp"

namespace {

using namespace svc_test;
using std::chrono::days;
using std::chrono::sys_days;
using std::chrono::year_month_day;

// uses-cert: stamp GOLD FB76-DD70-EC25-792A
TEST(CivilCalendar, CountsTheDaysFromTheEpoch)
{
    EXPECT_EQ(sys_days(kEpochDate).time_since_epoch(), days{0});
    EXPECT_EQ(sys_days(kLeapDate).time_since_epoch(), days{kLeapDayDays});
}

// uses-cert: stamp GOLD 4EF6-B144-35A8-E008
TEST(CivilCalendar, FindsTheDateOfADayCount)
{
    EXPECT_EQ(year_month_day(sys_days(days{kLeapDayDays})), kLeapDate);
    EXPECT_EQ(year_month_day(sys_days(days{-1})), kDayBeforeTheEpoch);
}

}  // namespace
