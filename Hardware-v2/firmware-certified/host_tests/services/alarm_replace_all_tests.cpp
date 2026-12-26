// uses-cert: stamp-file GOLD 6AC5-7DD8-CCF9-1C22
/// @file
/// Tests of replacing the whole table of alarms.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "alarm_replace_all_test_constants.hpp"
#include "alarm_test_constants.hpp"
#include "typed_values.hpp"
#include "svc/alarm_schedule.hpp"

namespace {

using namespace alarm_test;
using svc::Alarm;
using svc::AlarmSchedule;
using svc_test::channelOf;

/// The DAB station of the rows.
// uses-cert: stamp GOLD 7DB2-F6F4-9482-C051
svc::DabTarget dabStation()
{
    return {channelOf(kDabIndex), kServiceId, kComponentId};
}

/// A row with no value left at its default.
// uses-cert: stamp GOLD 0D08-C20F-16F7-8DA0
svc::AlarmSpec usual()
{
    return {svc::AlarmAction::TurnOn, svc::AlarmState::Enabled,
            *svc::AlarmTime::make(kHour, kMinute, kEveryDay), dabStation(),
            *svc::AlarmSound::make(kTenthsVolume, kOneMinute, kTwoSeconds)};
}

/// The alarm of the usual values at that hour.
// uses-cert: stamp GOLD 7860-939F-FB39-6CF5
Alarm at(int hour)
{
    svc::AlarmSpec spec = usual();
    spec.time.hour = *svc::HourOfDay::make(hour);
    return *Alarm::create(spec);
}

/// A table with these alarms, ids from 1.
// uses-cert: stamp GOLD 8610-2CE6-6FF1-80EC
AlarmSchedule tableOf(const std::vector<Alarm>& alarms)
{
    AlarmSchedule schedule;
    for (const Alarm& alarm : alarms) {
        EXPECT_TRUE(schedule.add(alarm));
    }
    return schedule;
}

using Ids = std::vector<std::uint32_t>;

/// The identities of the table that replaces the first one, or nothing.
// uses-cert: stamp GOLD 4B69-6245-B79C-9230
std::vector<std::uint32_t> idsAfter(const AlarmSchedule& table,
                                    const std::vector<Alarm>& alarms)
{
    const auto replaced = table.replaceAll(alarms);
    EXPECT_TRUE(replaced);
    std::vector<std::uint32_t> ids;
    if (replaced) {
        for (const svc::AlarmEntry& entry : replaced->entries()) {
            ids.push_back(entry.id.value());
        }
    }
    return ids;
}

// uses-cert: stamp GOLD C654-16A7-2552-A86C
TEST(AlarmReplaceAll, KeepsEveryIdentityOfTheSameTable)
{
    const auto table = tableOf({at(1), at(2)});
    EXPECT_EQ(idsAfter(table, {at(1), at(2)}), (Ids{1, 2}));
    EXPECT_EQ(table.replaceAll(std::vector{at(1), at(2)})->nextId(),
              table.nextId());
}

// uses-cert: stamp GOLD 1161-9E62-57B5-B0AB
TEST(AlarmReplaceAll, KeepsTheIdentityOfARowThatMoved)
{
    const auto table = tableOf({at(1), at(2)});
    EXPECT_EQ(idsAfter(table, {at(2), at(1)}), (Ids{2, 1}));
}

// uses-cert: stamp GOLD 6ED9-8FD2-7F6D-B6E1
TEST(AlarmReplaceAll, HoldsTheAlarmsAskedInTheirOrder)
{
    const auto replaced =
        tableOf({at(1)}).replaceAll(std::vector{at(2), at(1)});
    ASSERT_TRUE(replaced);
    EXPECT_EQ(replaced->entries().front().alarm.spec().time.hour.value(), 2);
    EXPECT_EQ(replaced->entries().back().alarm.spec().time.hour.value(), 1);
}

/// The usual row with each value of its action, state and time changed.
// uses-cert: stamp GOLD 6D48-07FA-5BAD-64D9
std::vector<svc::AlarmSpec> changedTimes()
{
    std::vector<svc::AlarmSpec> rows(kTimeChanges, usual());
    rows[0].action = svc::AlarmAction::TurnOff;
    rows[1].state = svc::AlarmState::Disabled;
    rows[2].time = *svc::AlarmTime::make(kHour + 1, kMinute, kEveryDay);
    rows[kMinuteRow].time =
        *svc::AlarmTime::make(kHour, kMinute + 1, kEveryDay);
    rows[kDaysRow].time = *svc::AlarmTime::make(kHour, kMinute, kMondayOnly);
    return rows;
}

/// The usual row with each value of its station changed.
// uses-cert: stamp GOLD B24E-9C0C-20C3-0C75
std::vector<svc::AlarmSpec> changedStations()
{
    std::vector<svc::AlarmSpec> rows(kStationChanges, usual());
    rows[0].station = svc::TuneTarget{kFmKhz};
    rows[1].station =
        svc::DabTarget{channelOf(kDabIndex + 1), kServiceId, kComponentId};
    rows[2].station = svc::DabTarget{channelOf(kDabIndex), kServiceId + 1,
                                     kComponentId};
    rows[kComponentRow].station = svc::DabTarget{
        channelOf(kDabIndex), kServiceId, kComponentId + 1};
    return rows;
}

/// The usual row with each value of its sound changed.
// uses-cert: stamp GOLD 0310-2872-B4AD-1F94
std::vector<svc::AlarmSpec> changedSounds()
{
    std::vector<svc::AlarmSpec> rows(kSoundChanges, usual());
    rows[0].sound.volume = *core::VolumeLevel::make(kLoudestVolume);
    rows[1].sound.duration = *svc::AlarmDuration::make(kNoDuration);
    rows[2].sound.fadeIn = *svc::FadeIn::make(kNoFade);
    return rows;
}

/// Checks that each changed row is a new alarm for the usual table.
// uses-cert: stamp GOLD 4983-EE3D-49A3-712F
void expectNewIdentities(const std::vector<svc::AlarmSpec>& rows)
{
    const auto table = tableOf({*Alarm::create(usual())});
    std::size_t number = 0;
    for (const svc::AlarmSpec& row : rows) {
        EXPECT_EQ(idsAfter(table, {*Alarm::create(row)}), Ids{2}) << number++;
    }
}

// uses-cert: stamp GOLD 1722-1159-88EA-9E0F
TEST(AlarmReplaceAll, GivesANewIdentityWhenAnyValueDiffers)
{
    expectNewIdentities(changedTimes());
    expectNewIdentities(changedStations());
    expectNewIdentities(changedSounds());
}

// uses-cert: stamp GOLD E571-ABD1-A553-7242
TEST(AlarmReplaceAll, KeepsTwoEqualRowsAsTwoAlarms)
{
    const auto table = tableOf({at(1), at(1)});
    EXPECT_EQ(idsAfter(table, {at(1), at(1)}), (Ids{1, 2}));
}

// uses-cert: stamp GOLD AA1B-C9E0-2CF4-85F1
TEST(AlarmReplaceAll, MatchesAnIdentityOnlyOnce)
{
    const auto table = tableOf({at(1)});
    EXPECT_EQ(idsAfter(table, {at(1), at(1), at(1)}),
              (Ids{1, 2, kThirdId}));
    EXPECT_EQ(idsAfter(tableOf({at(1), at(1)}), {at(1)}), Ids{1});
}

// uses-cert: stamp GOLD BBC1-18AD-D40F-7CB5
TEST(AlarmReplaceAll, NeverGivesTheIdentityOfARemovedRowAgain)
{
    const auto table = tableOf({at(1), at(2)});
    const auto emptied = table.replaceAll({});
    ASSERT_TRUE(emptied);
    EXPECT_TRUE(emptied->entries().empty());
    EXPECT_EQ(idsAfter(*emptied, {at(1)}), Ids{kThirdId});
}

// uses-cert: stamp GOLD 36C6-3567-B830-3CF6
TEST(AlarmReplaceAll, RefusesNineAlarms)
{
    const std::vector<Alarm> nine(kCapacity + 1, at(1));
    EXPECT_EQ(AlarmSchedule{}.replaceAll(nine).error(),
              svc::AlarmScheduleError::Full);
}

// uses-cert: stamp GOLD B0D7-EAE3-F493-A314
TEST(AlarmReplaceAll, KeepsRowsButRefusesNewOnesWithNoIdentityLeft)
{
    const std::vector<svc::AlarmEntry> rows{{svc::AlarmId::fixed(1), at(1)}};
    const auto table =
        AlarmSchedule::restore(rows, svc::AlarmId::fixed(kLastId));
    ASSERT_TRUE(table);
    EXPECT_EQ(idsAfter(*table, {at(1)}), Ids{1});
    EXPECT_EQ(table->replaceAll(std::vector{at(2)}).error(),
              svc::AlarmScheduleError::Full);
}

}  // namespace
