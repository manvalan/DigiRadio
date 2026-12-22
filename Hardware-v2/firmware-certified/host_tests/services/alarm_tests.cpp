// uses-cert: stamp-file GOLD B6B6-FAD8-6709-2AB1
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
// uses-cert: stamp GOLD E44B-5102-6531-0675
AlarmSpec sounding(core::Level<core::ddB> volume,
                   core::Delay<svc::minute> duration,
                   core::Delay<core::s> fadeIn)
{
    AlarmSpec spec = turnOn(svc::TuneTarget{kFmKhz});
    spec.sound = *svc::AlarmSound::make(volume, duration, fadeIn);
    return spec;
}

/// Why the sound is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 4242-3C8A-BC4E-255E
std::optional<AlarmError> soundRefusal(core::Level<core::ddB> volume,
                                       core::Delay<svc::minute> duration,
                                       core::Delay<core::s> fadeIn)
{
    const auto sound = svc::AlarmSound::make(volume, duration, fadeIn);
    return sound ? std::nullopt : std::optional(sound.error());
}

// uses-cert: stamp GOLD 9CF4-E585-8253-A083
TEST(Alarm, AcceptsTheEdgesOfTheSound)
{
    EXPECT_FALSE(refusal(sounding(kLowestVolume, kNoDuration, kNoFade)));
    EXPECT_FALSE(refusal(sounding(kLoudestVolume, kLongestMinutes,
                                  kLongestFadeSeconds)));
}

// uses-cert: stamp GOLD EA07-0BC3-5CCC-AF02
TEST(Alarm, RefusesAVolumeOutOfRange)
{
    EXPECT_EQ(soundRefusal(kVolumeBelowRange, kNoDuration, kNoFade),
              AlarmError::BadVolume);
    EXPECT_EQ(soundRefusal(kVolumeAboveRange, kNoDuration, kNoFade),
              AlarmError::BadVolume);
}

// uses-cert: stamp GOLD 035A-1C22-4301-9ECF
TEST(Alarm, AcceptsEveryVolumeOfTheRadio)
{
    for (const auto volume : {kTenthsVolume, kLoudestVolume}) {
        const auto alarm =
            Alarm::create(sounding(volume, kNoDuration, kNoFade));
        ASSERT_TRUE(alarm);
        EXPECT_EQ(alarm->spec().sound.volume.value(), volume);
    }
}

// uses-cert: stamp GOLD 415E-9BEA-1D75-FA31
TEST(Alarm, RefusesADurationOutOfRange)
{
    EXPECT_EQ(soundRefusal(kLoudestVolume, kNegativeDuration, kNoFade),
              AlarmError::BadDuration);
    EXPECT_EQ(soundRefusal(kLoudestVolume, kMinutesAboveRange, kNoFade),
              AlarmError::BadDuration);
}

// uses-cert: stamp GOLD 1E8D-7ADA-D262-6D81
TEST(Alarm, RefusesAFadeInOutOfRange)
{
    EXPECT_EQ(soundRefusal(kLoudestVolume, kNoDuration, kNegativeFade),
              AlarmError::BadFadeIn);
    EXPECT_EQ(
        soundRefusal(kLoudestVolume, kNoDuration, kFadeAboveRangeSeconds),
        AlarmError::BadFadeIn);
}

// uses-cert: stamp GOLD 71AE-B5EC-75A8-5893
TEST(Alarm, KeepsTheCheckedValues)
{
    const auto alarm =
        Alarm::create(sounding(kLowestVolume, kOneMinute, kTwoSeconds));
    ASSERT_TRUE(alarm);
    EXPECT_EQ(alarm->spec().sound.volume.value(),
              kLowestVolume);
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
