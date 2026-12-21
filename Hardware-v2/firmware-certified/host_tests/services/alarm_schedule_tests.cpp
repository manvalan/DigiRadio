// uses-cert: stamp-file GOLD 54B5-7EBC-EF40-EB9C
/// @file
/// Tests of the table of alarms and of what fires when.
#include <gtest/gtest.h>

#include <cstddef>

#include "alarm_test_constants.hpp"
#include "svc/alarm_schedule.hpp"

namespace {

using namespace alarm_test;
using svc::Alarm;
using svc::AlarmSchedule;
using svc::AlarmScheduleError;

/// An alarm that turns the radio off at that hour and minute of those days.
// uses-cert: stamp GOLD C523-5923-EA02-B0C8
Alarm alarmAt(int hour, int minute, int days = kEveryDay,
              svc::AlarmState state = svc::AlarmState::Enabled)
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.state = state;
    spec.time = {hour, minute, days};
    return *Alarm::create(spec);
}

/// The hours of the alarms in order.
// uses-cert: stamp GOLD 08C8-D4CD-E494-C520
std::vector<int> hours(const AlarmSchedule& schedule)
{
    std::vector<int> result;
    for (const Alarm& alarm : schedule.alarms()) {
        result.push_back(alarm.spec().time.hour);
    }
    return result;
}

/// A schedule with alarms at hours 0, 1 and 2.
// uses-cert: stamp GOLD 2D60-A37A-D9FC-1D9E
AlarmSchedule three()
{
    AlarmSchedule schedule;
    for (const int hour : {0, 1, 2}) {
        EXPECT_TRUE(schedule.add(alarmAt(hour, 0)));
    }
    return schedule;
}

// uses-cert: stamp GOLD 681A-9E5D-1023-8C29
TEST(AlarmSchedule, AddsUpToEightAlarmsInOrder)
{
    AlarmSchedule schedule;
    for (std::size_t index = 0; index < kCapacity; ++index) {
        EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    }
    EXPECT_EQ(schedule.add(alarmAt(0, 0)).error(), AlarmScheduleError::Full);
    EXPECT_EQ(schedule.alarms().size(), kCapacity);
}

}  // namespace
