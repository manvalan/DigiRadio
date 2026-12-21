// uses-cert: stamp-file GOLD 05D0-5EC1-E9BB-124F
/// @file
/// Tests of one alarm and of its limits.
#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

#include "typed_values.hpp"
#include "alarm_test_constants.hpp"
#include "local_time_values.hpp"
#include "svc/alarm.hpp"

namespace {

using svc_test::channelOf;
using svc_test::localAt;

using namespace alarm_test;
using svc::Alarm;
using svc::AlarmError;
using svc::AlarmSpec;

/// The error of the spec, or nothing when it is accepted.
// uses-cert: stamp GOLD 008D-189C-AEE9-FAE9
std::optional<AlarmError> refusal(const AlarmSpec& spec)
{
    const auto alarm = Alarm::create(spec);
    return alarm ? std::nullopt : std::optional(alarm.error());
}

/// A spec with that time and every other value accepted.
// uses-cert: stamp GOLD 63C8-E7B9-E0B2-DFEE
AlarmSpec at(int hour, int minute, int days)
{
    AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = {hour, minute, days};
    return spec;
}

// uses-cert: stamp GOLD CAEB-0289-E8A5-FFBA
TEST(Alarm, AcceptsTheEdgesOfTheTime)
{
    EXPECT_FALSE(refusal(at(0, 0, kMondayOnly)));
    EXPECT_FALSE(refusal(at(kLastHour, kLastMinute, kEveryDay)));
}

// uses-cert: stamp GOLD 302A-476D-99DE-8600
TEST(Alarm, RefusesAnHourOutOfRange)
{
    EXPECT_EQ(refusal(at(kBelowZero, 0, kEveryDay)), AlarmError::BadHour);
    EXPECT_EQ(refusal(at(kHourAboveRange, 0, kEveryDay)),
              AlarmError::BadHour);
}

// uses-cert: stamp GOLD 984D-3CBD-3584-66EF
TEST(Alarm, RefusesAMinuteOutOfRange)
{
    EXPECT_EQ(refusal(at(0, kBelowZero, kEveryDay)), AlarmError::BadMinute);
    EXPECT_EQ(refusal(at(0, kMinuteAboveRange, kEveryDay)),
              AlarmError::BadMinute);
}

// uses-cert: stamp GOLD 79ED-C2EF-46DF-8468
TEST(Alarm, RefusesNoDayAndUnknownDays)
{
    EXPECT_EQ(refusal(at(0, 0, kNoDay)), AlarmError::BadDays);
    EXPECT_EQ(refusal(at(0, 0, kDaysAboveRange)), AlarmError::BadDays);
    EXPECT_EQ(refusal(at(0, 0, kBelowZero)), AlarmError::BadDays);
}

/// A spec that turns the radio on with that station.
// uses-cert: stamp GOLD F500-D440-81A2-3772
AlarmSpec turnOn(std::optional<svc::TuneTarget> station)
{
    AlarmSpec spec;
    spec.station = station;
    return spec;
}

// uses-cert: stamp GOLD 4A44-165B-CB16-B939
TEST(Alarm, NeedsAStationToTurnOn)
{
    EXPECT_EQ(refusal(turnOn(std::nullopt)), AlarmError::MissingStation);
    EXPECT_FALSE(refusal(turnOn(svc::TuneTarget{kFmKhz})));
    EXPECT_FALSE(
        refusal(turnOn(svc::DabTarget{channelOf(kDabIndex)})));
}

// uses-cert: stamp GOLD BC03-B8E2-CE89-7E7B
TEST(Alarm, RefusesAStationThatCannotBeTuned)
{
    EXPECT_EQ(refusal(turnOn(svc::TuneTarget{kFmOffRasterKhz})),
              AlarmError::BadStation);
    AlarmSpec off = turnOn(svc::TuneTarget{kFmOffRasterKhz});
    off.action = svc::AlarmAction::TurnOff;
    EXPECT_EQ(refusal(off), AlarmError::BadStation);
}

/// A spec with that sound and every other value accepted.
// uses-cert: stamp GOLD 1EAF-C298-19E2-57CD
AlarmSpec sounding(int volumeDb, int durationMinutes, int fadeInSeconds)
{
    AlarmSpec spec = turnOn(svc::TuneTarget{kFmKhz});
    spec.sound = {volumeDb, durationMinutes, fadeInSeconds};
    return spec;
}

// uses-cert: stamp GOLD 35EA-35A0-FC46-6E13
TEST(Alarm, AcceptsTheEdgesOfTheSound)
{
    EXPECT_FALSE(refusal(sounding(kLowestVolumeDb, 0, 0)));
    EXPECT_FALSE(refusal(sounding(0, kLongestMinutes, kLongestFadeSeconds)));
}

// uses-cert: stamp GOLD 21F9-9281-3189-70DF
TEST(Alarm, RefusesAVolumeOutOfRange)
{
    EXPECT_EQ(refusal(sounding(kVolumeBelowRangeDb, 0, 0)),
              AlarmError::BadVolume);
    EXPECT_EQ(refusal(sounding(1, 0, 0)), AlarmError::BadVolume);
}

// uses-cert: stamp GOLD 46FA-15DF-7ED3-A9AB
TEST(Alarm, RefusesADurationOutOfRange)
{
    EXPECT_EQ(refusal(sounding(0, kBelowZero, 0)), AlarmError::BadDuration);
    EXPECT_EQ(refusal(sounding(0, kMinutesAboveRange, 0)),
              AlarmError::BadDuration);
}

// uses-cert: stamp GOLD DF5A-D18E-33A8-3A83
TEST(Alarm, RefusesAFadeInOutOfRange)
{
    EXPECT_EQ(refusal(sounding(0, 0, kBelowZero)), AlarmError::BadFadeIn);
    EXPECT_EQ(refusal(sounding(0, 0, kFadeAboveRangeSeconds)),
              AlarmError::BadFadeIn);
}

// uses-cert: stamp GOLD 15CF-14F3-6004-4B9A
TEST(Alarm, KeepsTheCheckedValues)
{
    const auto alarm = Alarm::create(sounding(kLowestVolumeDb, 1, 2));
    ASSERT_TRUE(alarm);
    EXPECT_EQ(alarm->spec().sound.volumeDb, kLowestVolumeDb);
    EXPECT_EQ(alarm->spec().sound.durationMinutes, 1);
    EXPECT_EQ(alarm->spec().sound.fadeInSeconds, 2);
}

/// An enabled alarm at kHour:kMinute on those days.
// uses-cert: stamp GOLD 3FA3-6B97-6DFA-8AEC
Alarm onDays(int daysMask)
{
    return *Alarm::create(at(kHour, kMinute, daysMask));
}

// uses-cert: stamp GOLD 29CD-067C-2D05-4A0C
TEST(Alarm, CountsNoMinuteAtItsOwnTime)
{
    EXPECT_EQ(onDays(kMondayOnly)
                  .minutesFrom(localAt(svc::Weekday::Monday, kHour, kMinute)),
              0U);
}

// uses-cert: stamp GOLD 5242-4F02-251F-8E06
TEST(Alarm, WaitsAWholeWeekAfterItsOnlyMinute)
{
    EXPECT_EQ(
        onDays(kMondayOnly)
            .minutesFrom(localAt(svc::Weekday::Monday, kHour, kMinute + 1)),
        kWeekMinutes - 1);
}

// uses-cert: stamp GOLD 8DB4-5DF3-80CD-E1A1
TEST(Alarm, CountsAcrossTheEndOfSunday)
{
    EXPECT_EQ(onDays(kMondayOnly)
                  .minutesFrom(localAt(kSunday, kLastHour, kLastMinute)),
              kMinutesFromSundayEnd);
}

// uses-cert: stamp GOLD 4882-3D74-A23C-4E7B
TEST(Alarm, TakesTheNearestOfItsDays)
{
    EXPECT_EQ(onDays(kMondayAndSunday)
                  .minutesFrom(localAt(kSaturday, kHour, kMinute)),
              kDayMinutes);
}

// uses-cert: stamp GOLD 880B-59EB-A0FB-67E3
TEST(Alarm, NeverFiresWhenDisabled)
{
    AlarmSpec spec = at(kHour, kMinute, kEveryDay);
    spec.state = svc::AlarmState::Disabled;
    EXPECT_FALSE(Alarm::create(spec)->minutesFrom(
        localAt(svc::Weekday::Monday, kHour, kMinute)));
}

}  // namespace
