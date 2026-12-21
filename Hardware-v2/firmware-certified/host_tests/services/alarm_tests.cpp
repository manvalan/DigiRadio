// uses-cert: stamp-file GOLD 510F-6D5E-9118-6D53
/// @file
/// Tests of one alarm and of its limits.
#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

#include "alarm_test_constants.hpp"
#include "svc/alarm.hpp"

namespace {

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

// uses-cert: stamp GOLD B731-2258-1B7F-C8A6
TEST(Alarm, NeedsAStationToTurnOn)
{
    EXPECT_EQ(refusal(turnOn(std::nullopt)), AlarmError::MissingStation);
    EXPECT_FALSE(refusal(turnOn(svc::TuneTarget{kFmKhz})));
    EXPECT_FALSE(refusal(turnOn(svc::DabTarget{kDabIndex})));
}

// uses-cert: stamp GOLD 854F-2B03-18EC-05FE
TEST(Alarm, RefusesAStationThatCannotBeTuned)
{
    EXPECT_EQ(refusal(turnOn(svc::TuneTarget{kFmOffRasterKhz})),
              AlarmError::BadStation);
    AlarmSpec off = turnOn(svc::DabTarget{kDabIndexAboveRange});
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

}  // namespace
