// uses-cert: stamp-file GOLD 1B15-9FC5-E8D8-71FC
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

/// The position of the table.
// uses-cert: stamp GOLD 3F83-D342-70CE-3C3F
svc::AlarmPosition positionAt(std::size_t index)
{
    return *svc::AlarmPosition::make(index);
}

/// An alarm that turns the radio off at that hour and minute of those days.
// uses-cert: stamp GOLD 92E1-9A7C-089A-4566
Alarm alarmAt(int hour, int minute, int days = kEveryDay)
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = *svc::AlarmTime::make(hour, minute, days);
    return *Alarm::create(spec);
}

/// A disabled alarm of every day at that hour.
// uses-cert: stamp GOLD F24D-B652-A466-3984
Alarm disabledAt(int hour)
{
    svc::AlarmSpec spec = alarmAt(hour, 0).spec();
    spec.state = svc::AlarmState::Disabled;
    return *Alarm::create(spec);
}

/// The hours of the alarms in order.
// uses-cert: stamp GOLD EDF1-02C9-CC97-16CE
std::vector<int> hours(const AlarmSchedule& schedule)
{
    std::vector<int> result;
    for (const Alarm& alarm : schedule.alarms()) {
        result.push_back(alarm.spec().time.hour.value());
    }
    return result;
}

/// A schedule with alarms at hours 0, 1 and 2.
// uses-cert: stamp GOLD EF3B-AEEA-DEDE-14E5
AlarmSchedule three()
{
    AlarmSchedule schedule;
    for (const int hour : {0, 1, 2}) {
        EXPECT_TRUE(schedule.add(alarmAt(hour, 0)));
    }
    return schedule;
}

// uses-cert: stamp GOLD 3287-7467-41B6-B6B0
TEST(AlarmSchedule, AddsUpToEightAlarmsInOrder)
{
    AlarmSchedule schedule;
    for (std::size_t index = 0; index < kCapacity; ++index) {
        EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    }
    EXPECT_EQ(schedule.add(alarmAt(0, 0)).error(), AlarmScheduleError::Full);
    EXPECT_EQ(schedule.alarms().size(), kCapacity);
}

// uses-cert: stamp GOLD 2ED0-0065-7C0C-BDF8
TEST(AlarmSchedule, RemovesTheAlarmAtAPosition)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.removeAt(positionAt(1)));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, 2}));
    EXPECT_EQ(schedule.removeAt(positionAt(2)).error(),
              AlarmScheduleError::NotFound);
}

// uses-cert: stamp GOLD C64E-D401-8AC2-D626
TEST(AlarmSchedule, ReplacesTheAlarmAtAPosition)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.replaceAt(positionAt(1), alarmAt(kHour, 0)));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, kHour, 2}));
    EXPECT_FALSE(svc::AlarmPosition::make(kCapacity));
    EXPECT_EQ(
        schedule.replaceAt(positionAt(kCapacity - 1), alarmAt(0, 0)).error(),
        AlarmScheduleError::NotFound);
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, kHour, 2}));
}

// uses-cert: stamp GOLD E25C-A815-8F8C-3D07
TEST(AlarmSchedule, HasNothingDueWhenEmpty)
{
    EXPECT_FALSE(AlarmSchedule{}.due(localAt(svc::Weekday::Monday, 0, 0)));
}

// uses-cert: stamp GOLD 3F4D-976D-E513-78E3
TEST(AlarmSchedule, IsDueOnlyInTheExactMinute)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute)),
              positionAt(0));
    EXPECT_FALSE(
        schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute - 1)));
    EXPECT_FALSE(
        schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute + 1)));
    EXPECT_FALSE(schedule.due(localAt(kSunday, kHour, kMinute)));
}

// uses-cert: stamp GOLD 55DA-1FDF-B5B3-1082
TEST(AlarmSchedule, GivesTheFirstOfTheDueAlarms)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.add(alarmAt(1, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, 1, 0)), positionAt(1));
}

// uses-cert: stamp GOLD 45E2-E254-CA82-BB19
TEST(AlarmSchedule, SkipsADisabledAlarmThatWouldBeDue)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.due(localAt(svc::Weekday::Monday, kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, kHour, 0)),
              positionAt(1));
}

/// Position and minutes of the next alarm, to compare them at once.
std::pair<std::size_t, core::Delay<core::s>>
// uses-cert: stamp GOLD B8BE-AC9F-5AD8-078F
nextAt(const AlarmSchedule& schedule, svc::LocalTime now) {
    const auto next = schedule.next(now);
    EXPECT_TRUE(next);
    const svc::NextAlarm found = next.value_or(svc::NextAlarm{});
    return {found.position.value(), found.fromNow};
}

// uses-cert: stamp GOLD E981-B4B4-184B-219A
TEST(AlarmSchedule, HasNoNextAlarmWhenNoneIsEnabled)
{
    AlarmSchedule schedule;
    EXPECT_FALSE(schedule.next(localAt(svc::Weekday::Monday, 0, 0)));
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.next(localAt(svc::Weekday::Monday, 0, 0)));
}

// uses-cert: stamp GOLD 3067-6751-6EED-BD7B
TEST(AlarmSchedule, NamesTheSoonestAlarm)
{
    const AlarmSchedule schedule = three();
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, 1, 0)),
              (std::pair<std::size_t, core::Delay<core::s>>{
                  1, core::Delay<core::s>{0}}));
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, 1, 1)),
              (std::pair<std::size_t, core::Delay<core::s>>{
                  2, core::convertTo<core::s>(kMinutesToNextHour)}));
}

// uses-cert: stamp GOLD 7F19-D5AF-C061-1984
TEST(AlarmSchedule, LooksPastTheEndOfSunday)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kSundayOnly)));
    EXPECT_EQ(nextAt(schedule, localAt(kSunday, kLastHour, kLastMinute)),
              (std::pair<std::size_t, core::Delay<core::s>>{
                  0, core::convertTo<core::s>(kMinutesFromSundayEnd)}));
}

// uses-cert: stamp GOLD 3BD9-F329-8F26-65AD
TEST(AlarmSchedule, PrefersTheFirstOfTwoAtTheSameTime)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, kHour, 0)),
              (std::pair<std::size_t, core::Delay<core::s>>{
                  0, core::Delay<core::s>{0}}));
}

}  // namespace
