// uses-cert: stamp-file GOLD 4E80-6F42-0D88-38AE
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
// uses-cert: stamp GOLD 5712-52CC-7757-4540
svc::AlarmPosition positionAt(std::size_t index)
{
    return *svc::AlarmPosition::make(index);
}

/// An alarm that turns the radio off at that hour and minute of those days.
// uses-cert: stamp GOLD FAF9-402A-937E-005D
Alarm alarmAt(int hour, int minute, int days = kEveryDay)
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = *svc::AlarmTime::make(hour, minute, days);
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
// uses-cert: stamp GOLD DE01-225F-CE81-D17F
std::vector<int> hours(const AlarmSchedule& schedule)
{
    std::vector<int> result;
    for (const Alarm& alarm : schedule.alarms()) {
        result.push_back(alarm.spec().time.hour.value());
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

// uses-cert: stamp GOLD 5293-D277-39CD-6305
TEST(AlarmSchedule, RemovesTheAlarmAtAPosition)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.removeAt(positionAt(1)));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, 2}));
    EXPECT_EQ(schedule.removeAt(positionAt(2)).error(),
              AlarmScheduleError::NotFound);
}

// uses-cert: stamp GOLD B743-F641-7759-871E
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

// uses-cert: stamp GOLD B1D8-99A6-0FC4-55ED
TEST(AlarmSchedule, HasNothingDueWhenEmpty)
{
    EXPECT_FALSE(AlarmSchedule{}.due(localAt(svc::Weekday::Monday, 0, 0)));
}

// uses-cert: stamp GOLD 3CA1-E182-5DA9-B0D6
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

// uses-cert: stamp GOLD C607-963E-0D75-F1BB
TEST(AlarmSchedule, GivesTheFirstOfTheDueAlarms)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.add(alarmAt(1, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, 1, 0)), positionAt(1));
}

// uses-cert: stamp GOLD 9355-FC3A-C695-D40E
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
// uses-cert: stamp GOLD 4940-EE13-FE6C-6E9D
nextAt(const AlarmSchedule& schedule, svc::LocalTime now) {
    const auto next = schedule.next(now);
    EXPECT_TRUE(next);
    const svc::NextAlarm found = next.value_or(svc::NextAlarm{});
    return {found.position.value(), found.fromNow};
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

// uses-cert: stamp GOLD 5DA0-277F-D794-17DE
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

// uses-cert: stamp GOLD B1FE-FC14-B339-4628
TEST(AlarmSchedule, LooksPastTheEndOfSunday)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kSundayOnly)));
    EXPECT_EQ(nextAt(schedule, localAt(kSunday, kLastHour, kLastMinute)),
              (std::pair<std::size_t, core::Delay<core::s>>{
                  0, core::convertTo<core::s>(kMinutesFromSundayEnd)}));
}

// uses-cert: stamp GOLD 6ECC-CA45-E26E-2081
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
