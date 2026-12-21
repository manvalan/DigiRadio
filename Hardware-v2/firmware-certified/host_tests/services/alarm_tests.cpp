// uses-cert: stamp-file GOLD DAAC-D94D-3E39-512C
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
// uses-cert: stamp GOLD 45C5-0CBF-7F23-287B
AlarmSpec at(int hour, int minute, int days)
{
    AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = *svc::AlarmTime::make(hour, minute, days);
    return spec;
}

/// Why the time is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 4819-6FB1-9CCC-A5BE
std::optional<AlarmError> timeRefusal(int hour, int minute, int days)
{
    const auto time = svc::AlarmTime::make(hour, minute, days);
    return time ? std::nullopt : std::optional(time.error());
}

// uses-cert: stamp GOLD CAEB-0289-E8A5-FFBA
TEST(Alarm, AcceptsTheEdgesOfTheTime)
{
    EXPECT_FALSE(refusal(at(0, 0, kMondayOnly)));
    EXPECT_FALSE(refusal(at(kLastHour, kLastMinute, kEveryDay)));
}

// uses-cert: stamp GOLD 8CE9-2007-0EA3-F132
TEST(Alarm, RefusesAnHourOutOfRange)
{
    EXPECT_EQ(timeRefusal(kBelowZero, 0, kEveryDay), AlarmError::BadHour);
    EXPECT_EQ(timeRefusal(kHourAboveRange, 0, kEveryDay),
              AlarmError::BadHour);
}

// uses-cert: stamp GOLD 3A87-8F27-3678-F006
TEST(Alarm, RefusesAMinuteOutOfRange)
{
    EXPECT_EQ(timeRefusal(0, kBelowZero, kEveryDay), AlarmError::BadMinute);
    EXPECT_EQ(timeRefusal(0, kMinuteAboveRange, kEveryDay),
              AlarmError::BadMinute);
}

// uses-cert: stamp GOLD CA3F-B5C5-F292-71B5
TEST(Alarm, RefusesNoDayAndUnknownDays)
{
    EXPECT_EQ(timeRefusal(0, 0, kNoDay), AlarmError::BadDays);
    EXPECT_EQ(timeRefusal(0, 0, kDaysAboveRange), AlarmError::BadDays);
    EXPECT_EQ(timeRefusal(0, 0, kBelowZero), AlarmError::BadDays);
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
// uses-cert: stamp GOLD 46F7-433E-789A-579D
AlarmSpec sounding(core::Level<core::dB> volume,
                   core::Delay<svc::minute> duration,
                   core::Delay<core::s> fadeIn)
{
    AlarmSpec spec = turnOn(svc::TuneTarget{kFmKhz});
    spec.sound = *svc::AlarmSound::make(volume, duration, fadeIn);
    return spec;
}

/// Why the sound is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD D431-E971-A8D3-BF6B
std::optional<AlarmError> soundRefusal(core::Level<core::dB> volume,
                                       core::Delay<svc::minute> duration,
                                       core::Delay<core::s> fadeIn)
{
    const auto sound = svc::AlarmSound::make(volume, duration, fadeIn);
    return sound ? std::nullopt : std::optional(sound.error());
}

/// A spec with that volume, built without the factory of the sound.
// uses-cert: stamp GOLD 44C0-4601-16F2-F6D8
AlarmSpec atLevel(core::Level<core::ddB> level)
{
    AlarmSpec spec = turnOn(svc::TuneTarget{kFmKhz});
    spec.sound.volume = *core::VolumeLevel::make(level);
    return spec;
}

// uses-cert: stamp GOLD 074E-387A-4A3A-94D2
TEST(Alarm, AcceptsTheEdgesOfTheSound)
{
    EXPECT_FALSE(refusal(sounding(kLowestVolumeDb, kNoDuration, kNoFade)));
    EXPECT_FALSE(refusal(sounding(kLoudestVolumeDb, kLongestMinutes,
                                  kLongestFadeSeconds)));
}

// uses-cert: stamp GOLD 5F26-A99E-15ED-17F6
TEST(Alarm, RefusesAVolumeOutOfRange)
{
    EXPECT_EQ(soundRefusal(kVolumeBelowRangeDb, kNoDuration, kNoFade),
              AlarmError::BadVolume);
    EXPECT_EQ(soundRefusal(kAboveZeroVolumeDb, kNoDuration, kNoFade),
              AlarmError::BadVolume);
}

// uses-cert: stamp GOLD 5E4F-4FA5-0233-DED8
TEST(Alarm, RefusesAVolumeTheRadioCannotPlay)
{
    EXPECT_EQ(refusal(atLevel(kAboveZeroVolume)), AlarmError::BadVolume);
    EXPECT_EQ(refusal(atLevel(kFractionalVolume)), AlarmError::BadVolume);
}

// uses-cert: stamp GOLD FE5B-C321-207C-A650
TEST(Alarm, RefusesADurationOutOfRange)
{
    EXPECT_EQ(soundRefusal(kLoudestVolumeDb, kNegativeDuration, kNoFade),
              AlarmError::BadDuration);
    EXPECT_EQ(soundRefusal(kLoudestVolumeDb, kMinutesAboveRange, kNoFade),
              AlarmError::BadDuration);
}

// uses-cert: stamp GOLD 25CE-126C-0925-FBFE
TEST(Alarm, RefusesAFadeInOutOfRange)
{
    EXPECT_EQ(soundRefusal(kLoudestVolumeDb, kNoDuration, kNegativeFade),
              AlarmError::BadFadeIn);
    EXPECT_EQ(
        soundRefusal(kLoudestVolumeDb, kNoDuration, kFadeAboveRangeSeconds),
        AlarmError::BadFadeIn);
}

// uses-cert: stamp GOLD 3E40-AAD0-9831-291A
TEST(Alarm, KeepsTheCheckedValues)
{
    const auto alarm =
        Alarm::create(sounding(kLowestVolumeDb, kOneMinute, kTwoSeconds));
    ASSERT_TRUE(alarm);
    EXPECT_EQ(alarm->spec().sound.volume.value(),
              core::convertTo<core::ddB>(kLowestVolumeDb));
    EXPECT_EQ(alarm->spec().sound.duration.value(), kOneMinute);
    EXPECT_EQ(alarm->spec().sound.fadeIn.value(), kTwoSeconds);
}

/// An enabled alarm at kHour:kMinute on those days.
// uses-cert: stamp GOLD 3FA3-6B97-6DFA-8AEC
Alarm onDays(int daysMask)
{
    return *Alarm::create(at(kHour, kMinute, daysMask));
}

// uses-cert: stamp GOLD 0E16-25CF-EE62-AE16
TEST(Alarm, CountsNoMinuteAtItsOwnTime)
{
    EXPECT_EQ(onDays(kMondayOnly)
                  .timeUntil(localAt(svc::Weekday::Monday, kHour, kMinute)),
              core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD 470C-C038-D811-6277
TEST(Alarm, WaitsAWholeWeekAfterItsOnlyMinute)
{
    EXPECT_EQ(
        onDays(kMondayOnly)
            .timeUntil(localAt(svc::Weekday::Monday, kHour, kMinute + 1)),
        core::convertTo<core::s>(kWeekMinutes - kOneMinute));
}

// uses-cert: stamp GOLD 29A5-A80F-2484-FD2A
TEST(Alarm, CountsAcrossTheEndOfSunday)
{
    EXPECT_EQ(onDays(kMondayOnly)
                  .timeUntil(localAt(kSunday, kLastHour, kLastMinute)),
              core::convertTo<core::s>(kMinutesFromSundayEnd));
}

// uses-cert: stamp GOLD 2D91-3CA5-E66D-B519
TEST(Alarm, TakesTheNearestOfItsDays)
{
    EXPECT_EQ(onDays(kMondayAndSunday)
                  .timeUntil(localAt(kSaturday, kHour, kMinute)),
              core::convertTo<core::s>(kDayMinutes));
}

// uses-cert: stamp GOLD AACF-F841-7A9D-81CB
TEST(Alarm, NeverFiresWhenDisabled)
{
    AlarmSpec spec = at(kHour, kMinute, kEveryDay);
    spec.state = svc::AlarmState::Disabled;
    EXPECT_FALSE(Alarm::create(spec)->timeUntil(
        localAt(svc::Weekday::Monday, kHour, kMinute)));
}

}  // namespace
