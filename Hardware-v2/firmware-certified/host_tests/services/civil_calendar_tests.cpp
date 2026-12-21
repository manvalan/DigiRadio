// uses-cert: stamp-file GOLD E913-DE2B-0DA3-3B28
/// @file
/// Tests of the civil calendar arithmetic.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "svc/civil_calendar.hpp"

namespace {

using namespace svc_test;

// uses-cert: stamp GOLD 91C2-A36F-0968-3DB8
TEST(CivilCalendar, CountsTheDaysFromTheEpoch)
{
    EXPECT_EQ(svc::daysFromCivil({kEpochYear, 1, 1}), 0);
    EXPECT_EQ(svc::daysFromCivil({kLeapYear, kLeapMonth, kLeapDay}),
              kLeapDayDays);
}

// uses-cert: stamp GOLD 4D78-2677-38E7-C2C4
TEST(CivilCalendar, FindsTheDateOfADayCount)
{
    const svc::CivilDate leap = svc::civilFromDays(kLeapDayDays);
    EXPECT_EQ(leap, (svc::CivilDate{kLeapYear, kLeapMonth, kLeapDay}));
    EXPECT_EQ(svc::civilFromDays(-1),
              (svc::CivilDate{kEpochYear - 1, kDecember, kLastOfDecember}));
}

}  // namespace
