// uses-cert: stamp-file GOLD 7AF2-117A-EA37-09D4
/// @file
/// Tests of the civil calendar arithmetic.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "svc/civil_calendar.hpp"

namespace {

using namespace svc_test;

// uses-cert: stamp GOLD D042-6472-AB2D-EE22
TEST(CivilCalendar, CountsTheDaysFromTheEpoch)
{
    EXPECT_EQ(svc::daysFromCivil({kEpochYear, 1, 1}), 0);
    EXPECT_EQ(svc::daysFromCivil({kLeapYear, kLeapMonth, kLeapDay}),
              kLeapDayDays);
}

}  // namespace
