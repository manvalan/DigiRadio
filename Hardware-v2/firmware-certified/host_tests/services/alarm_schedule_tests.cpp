// uses-cert: stamp-file GOLD C625-15ED-1140-A91B
/// @file
/// Tests of the table of alarms and of what fires when.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "alarm_test_constants.hpp"
#include "local_time_values.hpp"
#include "svc/alarm_schedule.hpp"

namespace {

using namespace alarm_test;
using svc_test::localAt;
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

// uses-cert: stamp GOLD B1D8-99A6-0FC4-55ED
TEST(AlarmSchedule, HasNothingDueWhenEmpty)
{
    EXPECT_FALSE(AlarmSchedule{}.due(localAt(svc::Weekday::Monday, 0, 0)));
}

// uses-cert: stamp GOLD 6D14-6C6E-FE15-6BD6
TEST(AlarmSchedule, IsDueOnlyInTheExactMinute)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute)), 0U);
    EXPECT_FALSE(
        schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute - 1)));
    EXPECT_FALSE(
        schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute + 1)));
    EXPECT_FALSE(schedule.due(localAt(kSunday, kHour, kMinute)));
}

// uses-cert: stamp GOLD E878-28F7-C20E-2310
TEST(AlarmSchedule, GivesTheFirstOfTheDueAlarms)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.add(alarmAt(1, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, 1, 0)), 1U);
}

// uses-cert: stamp GOLD 3A09-D0D9-842D-3D31
TEST(AlarmSchedule, SkipsADisabledAlarmThatWouldBeDue)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.due(localAt(svc::Weekday::Monday, kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, kHour, 0)), 1U);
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

// uses-cert: stamp GOLD D900-C98B-CAB4-97D1
TEST(AlarmSchedule, HasNoNextAlarmWhenNoneIsEnabled)
{
    AlarmSchedule schedule;
    EXPECT_FALSE(schedule.next(localAt(svc::Weekday::Monday, 0, 0)));
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.next(localAt(svc::Weekday::Monday, 0, 0)));
}

// uses-cert: stamp GOLD CD03-4B10-9744-453A
TEST(AlarmSchedule, NamesTheSoonestAlarm)
{
    const AlarmSchedule schedule = three();
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, 1, 0)),
              (std::pair<std::size_t, std::uint32_t>{1, 0}));
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, 1, 1)),
              (std::pair<std::size_t, std::uint32_t>{2, kMinutesToNextHour}));
}

// uses-cert: stamp GOLD 54FB-494A-F46D-6869
TEST(AlarmSchedule, LooksPastTheEndOfSunday)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kSundayOnly)));
    EXPECT_EQ(nextAt(schedule, localAt(kSunday, kLastHour, kLastMinute)),
              (std::pair<std::size_t, std::uint32_t>{0,
                                                     kMinutesFromSundayEnd}));
}

// uses-cert: stamp GOLD 92A4-7058-C55D-2320
TEST(AlarmSchedule, PrefersTheFirstOfTwoAtTheSameTime)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, kHour, 0)),
              (std::pair<std::size_t, std::uint32_t>{0, 0}));
}

}  // namespace
