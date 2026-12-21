// uses-cert: stamp-file GOLD 3EF0-1F7D-31D4-87FC
/// @file
/// Tests of the table of alarms and of what fires when.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "alarm_test_constants.hpp"
#include "svc/alarm_schedule.hpp"

namespace {

using namespace alarm_test;
using svc::Alarm;
using svc::AlarmSchedule;
using svc::AlarmScheduleError;

/// An alarm that turns the radio off at that hour and minute of those days.
// uses-cert: stamp GOLD CCD6-66A9-1D91-AD0C
Alarm alarmAt(int hour, int minute, int days = kEveryDay)
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = {hour, minute, days};
    return *Alarm::create(spec);
}

/// A disabled alarm of every day at that hour.
// uses-cert: stamp GOLD C675-8292-680D-0D5D
Alarm disabledAt(int hour)
{
    svc::AlarmSpec spec = alarmAt(hour, 0).spec();
    spec.state = svc::AlarmState::Disabled;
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

// uses-cert: stamp GOLD 3935-5EEE-26F8-E00C
TEST(AlarmSchedule, AddsUpToEightAlarmsInOrder)
{
    AlarmSchedule schedule;
    for (std::size_t index = 0; index < kCapacity; ++index) {
        EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    }
    EXPECT_EQ(schedule.add(alarmAt(0, 0)).error(), AlarmScheduleError::Full);
    EXPECT_EQ(schedule.alarms().size(), kCapacity);
}

// uses-cert: stamp GOLD DBF8-E552-EFEC-4C3F
TEST(AlarmSchedule, RemovesTheAlarmAtAPosition)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.removeAt(1));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, 2}));
    EXPECT_EQ(schedule.removeAt(2).error(), AlarmScheduleError::NotFound);
}

// uses-cert: stamp GOLD A076-BDD5-F32C-D748
TEST(AlarmSchedule, ReplacesTheAlarmAtAPosition)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.replaceAt(1, alarmAt(kHour, 0)));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, kHour, 2}));
    EXPECT_EQ(schedule.replaceAt(kCapacity, alarmAt(0, 0)).error(),
              AlarmScheduleError::NotFound);
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, kHour, 2}));
}

// uses-cert: stamp GOLD 55A9-7EFC-A89E-B590
TEST(AlarmSchedule, HasNothingDueWhenEmpty)
{
    EXPECT_FALSE(AlarmSchedule{}.due({0, 0, 0}));
}

// uses-cert: stamp GOLD 7A98-36DB-5080-0A98
TEST(AlarmSchedule, IsDueOnlyInTheExactMinute)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_EQ(schedule.due({0, kHour, kMinute}), 0U);
    EXPECT_FALSE(schedule.due({0, kHour, kMinute - 1}));
    EXPECT_FALSE(schedule.due({0, kHour, kMinute + 1}));
    EXPECT_FALSE(schedule.due({kSunday, kHour, kMinute}));
}

// uses-cert: stamp GOLD 9F34-4280-52CE-7039
TEST(AlarmSchedule, GivesTheFirstOfTheDueAlarms)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.add(alarmAt(1, 0)));
    EXPECT_EQ(schedule.due({0, 1, 0}), 1U);
}

// uses-cert: stamp GOLD EE1B-9286-A93E-C367
TEST(AlarmSchedule, SkipsADisabledAlarmThatWouldBeDue)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.due({0, kHour, 0}));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(schedule.due({0, kHour, 0}), 1U);
}

/// Position and minutes of the next alarm, to compare them at once.
// uses-cert: stamp GOLD C169-359B-936E-7030
std::pair<std::size_t, std::uint32_t> nextAt(const AlarmSchedule& schedule,
                                             svc::LocalTime now)
{
    const auto next = schedule.next(now);
    EXPECT_TRUE(next);
    const svc::NextAlarm found = next.value_or(svc::NextAlarm{});
    return {found.index, found.minutesFromNow};
}

// uses-cert: stamp GOLD 735D-3AC4-D446-CF8D
TEST(AlarmSchedule, HasNoNextAlarmWhenNoneIsEnabled)
{
    AlarmSchedule schedule;
    EXPECT_FALSE(schedule.next({0, 0, 0}));
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.next({0, 0, 0}));
}

// uses-cert: stamp GOLD 58BD-6FCD-5BB6-D1D7
TEST(AlarmSchedule, NamesTheSoonestAlarm)
{
    const AlarmSchedule schedule = three();
    EXPECT_EQ(nextAt(schedule, {0, 1, 0}),
              (std::pair<std::size_t, std::uint32_t>{1, 0}));
    EXPECT_EQ(nextAt(schedule, {0, 1, 1}),
              (std::pair<std::size_t, std::uint32_t>{2, kMinutesToNextHour}));
}

// uses-cert: stamp GOLD CB5B-07C3-134C-8FA9
TEST(AlarmSchedule, LooksPastTheEndOfSunday)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kSundayOnly)));
    EXPECT_EQ(nextAt(schedule, {kSunday, kLastHour, kLastMinute}),
              (std::pair<std::size_t, std::uint32_t>{0,
                                                     kMinutesFromSundayEnd}));
}

// uses-cert: stamp GOLD BC6D-E0A6-11E1-9782
TEST(AlarmSchedule, PrefersTheFirstOfTwoAtTheSameTime)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(nextAt(schedule, {0, kHour, 0}),
              (std::pair<std::size_t, std::uint32_t>{0, 0}));
}

}  // namespace
