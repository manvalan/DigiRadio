// uses-cert: stamp-file GOLD 6943-C123-3CD5-DC0A
/// @file
/// Tests of the table of alarms and of what fires when.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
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

/// The identity with this number.
// uses-cert: stamp GOLD 2BBE-ADC3-ED1B-064F
svc::AlarmId idOf(std::uint32_t number)
{
    return *svc::AlarmId::make(number);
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
// uses-cert: stamp GOLD E606-CDD6-54E1-4A9B
std::vector<int> hours(const AlarmSchedule& schedule)
{
    std::vector<int> result;
    for (const svc::AlarmEntry& entry : schedule.entries()) {
        result.push_back(entry.alarm.spec().time.hour.value());
    }
    return result;
}

/// The identities of the alarms in order.
// uses-cert: stamp GOLD B1C5-8D37-A3D9-3E5A
std::vector<std::uint32_t> ids(const AlarmSchedule& schedule)
{
    std::vector<std::uint32_t> result;
    for (const svc::AlarmEntry& entry : schedule.entries()) {
        result.push_back(entry.id.value());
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

// uses-cert: stamp GOLD 01CB-8D0D-3B56-FDC0
TEST(AlarmSchedule, AddsUpToEightAlarmsInOrder)
{
    AlarmSchedule schedule;
    for (std::size_t index = 0; index < kCapacity; ++index) {
        EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    }
    EXPECT_EQ(schedule.add(alarmAt(0, 0)).error(), AlarmScheduleError::Full);
    EXPECT_EQ(schedule.entries().size(), kCapacity);
}

// uses-cert: stamp GOLD 8D12-10AD-246D-3D71
TEST(AlarmSchedule, GivesEveryAlarmANewIdentity)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(0, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(0, 0)));
    EXPECT_EQ(ids(schedule), (std::vector<std::uint32_t>{1, 2}));
}

// uses-cert: stamp GOLD 32B6-41D9-0108-8F3E
TEST(AlarmSchedule, RemovesByIdentityAndNeverGivesItAgain)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.remove(idOf(2)));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, 2}));
    EXPECT_EQ(schedule.remove(idOf(2)).error(), AlarmScheduleError::NotFound);
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(ids(schedule),
              (std::vector<std::uint32_t>{1, kThirdId, kFourthId}));
}

// uses-cert: stamp GOLD 6995-78B4-A2B3-C1A0
TEST(AlarmSchedule, ReplacesAnAlarmAndKeepsItsIdentity)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.replace(idOf(2), alarmAt(kHour, 0)));
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, kHour, 2}));
    EXPECT_EQ(schedule.replace(idOf(kUnknownId), alarmAt(0, 0)).error(),
              AlarmScheduleError::NotFound);
    EXPECT_EQ(hours(schedule), (std::vector<int>{0, kHour, 2}));
    EXPECT_EQ(ids(schedule), (std::vector<std::uint32_t>{1, 2, kThirdId}));
}

/// Why the rows and the next identity are not a table, or nothing.
// uses-cert: stamp GOLD F7DC-BE57-00A1-524F
std::optional<AlarmScheduleError> restoreRefusal(
    const std::vector<std::uint32_t>& numbers, std::uint32_t nextId)
{
    std::vector<svc::AlarmEntry> entries;
    for (const std::uint32_t number : numbers) {
        entries.push_back({idOf(number), alarmAt(kHour, 0)});
    }
    const auto schedule = AlarmSchedule::restore(entries, idOf(nextId));
    return schedule ? std::nullopt : std::optional(schedule.error());
}

// uses-cert: stamp GOLD D22A-51B0-2B24-185A
TEST(AlarmSchedule, RestoresRowsAndTheNextIdentity)
{
    const AlarmSchedule first = three();
    auto restored = AlarmSchedule::restore(first.entries(), idOf(kUnknownId));
    ASSERT_TRUE(restored);
    EXPECT_EQ(ids(*restored), ids(first));
    EXPECT_EQ(restored->nextId(), idOf(kUnknownId));
    EXPECT_TRUE(restored->add(alarmAt(0, 0)));
    EXPECT_EQ(restored->entries().back().id, idOf(kUnknownId));
}

// uses-cert: stamp GOLD F6DA-F3F5-396A-2422
TEST(AlarmSchedule, RefusesToRestoreAWrongTable)
{
    EXPECT_EQ(restoreRefusal({1, 1}, kUnknownId),
              AlarmScheduleError::Corrupt);
    EXPECT_EQ(restoreRefusal({1, kThirdId}, kThirdId),
              AlarmScheduleError::Corrupt);
    EXPECT_EQ(restoreRefusal({kThirdId, 1}, 2), AlarmScheduleError::Corrupt);
    EXPECT_EQ(restoreRefusal({kNineIds.begin(), kNineIds.end()},
                             kUnknownId + 1),
              AlarmScheduleError::Corrupt);
    EXPECT_FALSE(restoreRefusal({}, 1));
}

// uses-cert: stamp GOLD 6F09-E4D8-0854-495A
TEST(AlarmSchedule, IsFullWhenTheIdentitiesAreUsedUp)
{
    auto schedule = AlarmSchedule::restore({}, idOf(kLastId));
    ASSERT_TRUE(schedule);
    EXPECT_EQ(schedule->add(alarmAt(0, 0)).error(), AlarmScheduleError::Full);
    EXPECT_TRUE(schedule->entries().empty());
}

// uses-cert: stamp GOLD E25C-A815-8F8C-3D07
TEST(AlarmSchedule, HasNothingDueWhenEmpty)
{
    EXPECT_FALSE(AlarmSchedule{}.due(localAt(svc::Weekday::Monday, 0, 0)));
}

// uses-cert: stamp GOLD 6AB8-32AC-A649-7B4C
TEST(AlarmSchedule, IsDueOnlyInTheExactMinute)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute)),
              idOf(1));
    EXPECT_FALSE(
        schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute - 1)));
    EXPECT_FALSE(
        schedule.due(localAt(svc::Weekday::Monday, kHour, kMinute + 1)));
    EXPECT_FALSE(schedule.due(localAt(kSunday, kHour, kMinute)));
}

// uses-cert: stamp GOLD 9FE9-F58D-E8A3-EC2C
TEST(AlarmSchedule, GivesTheFirstOfTheDueAlarms)
{
    AlarmSchedule schedule = three();
    EXPECT_TRUE(schedule.add(alarmAt(1, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, 1, 0)), idOf(2));
}

// uses-cert: stamp GOLD 0470-832A-37FB-FF50
TEST(AlarmSchedule, SkipsADisabledAlarmThatWouldBeDue)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(
        disabledAt(kHour)));
    EXPECT_FALSE(schedule.due(localAt(svc::Weekday::Monday, kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(schedule.due(localAt(svc::Weekday::Monday, kHour, 0)),
              idOf(2));
}

/// The identity of the next alarm, 0 when there is none.
// uses-cert: stamp GOLD 7A56-44B1-C103-0F58
std::uint32_t nextAt(const AlarmSchedule& schedule, svc::LocalTime now)
{
    const auto next = schedule.next(now);
    return next ? next->id.value() : 0;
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

// uses-cert: stamp GOLD 9CE8-ED36-61B2-641A
TEST(AlarmSchedule, NamesTheSoonestAlarm)
{
    const AlarmSchedule schedule = three();
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, 1, 0)), 2U);
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, 1, 1)),
              kThirdId);
}

// uses-cert: stamp GOLD 740D-1726-6163-727E
TEST(AlarmSchedule, LooksPastTheEndOfSunday)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kMondayOnly)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, kMinute, kSundayOnly)));
    EXPECT_EQ(nextAt(schedule, localAt(kSunday, kLastHour, kLastMinute)), 1U);
}

// uses-cert: stamp GOLD 6632-ABD7-2E1D-49C5
TEST(AlarmSchedule, PrefersTheFirstOfTwoAtTheSameTime)
{
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_TRUE(schedule.add(alarmAt(kHour, 0)));
    EXPECT_EQ(nextAt(schedule, localAt(svc::Weekday::Monday, kHour, 0)), 1U);
}

}  // namespace
