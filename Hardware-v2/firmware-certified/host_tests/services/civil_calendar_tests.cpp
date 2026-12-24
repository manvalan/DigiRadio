// uses-cert: stamp-file GOLD 91AB-9D41-F655-BA90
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

// uses-cert: stamp GOLD 72EE-B0D6-32B5-1506
TEST(CivilCalendar, CountsTheDaysFromTheEpoch)
{
    EXPECT_EQ(sys_days(kEpochDate).time_since_epoch(), days{0});
    EXPECT_EQ(sys_days(kLeapDate).time_since_epoch(), days{kLeapDayDays});
}

// uses-cert: stamp GOLD 8F53-A12A-012E-E41A
TEST(CivilCalendar, FindsTheDateOfADayCount)
{
    EXPECT_EQ(year_month_day(sys_days(days{kLeapDayDays})), kLeapDate);
    EXPECT_EQ(year_month_day(sys_days(days{-1})), kDayBeforeTheEpoch);
}

}  // namespace
