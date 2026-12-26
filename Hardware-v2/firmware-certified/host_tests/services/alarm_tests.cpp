// uses-cert: stamp-file GOLD 1256-B7EC-89AB-9753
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
// uses-cert: stamp GOLD 0740-C9A4-B43F-3649
std::optional<AlarmError> refusal(const AlarmSpec& spec)
{
    const auto alarm = Alarm::create(spec);
    return alarm ? std::nullopt : std::optional(alarm.error());
}

/// A spec with that time and every other value accepted.
// uses-cert: stamp GOLD 12B5-A27B-CCE9-DED9
AlarmSpec at(int hour, int minute, int days)
{
    AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = *svc::AlarmTime::make(hour, minute, days);
    return spec;
}

/// Why the time is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD CDD2-4AB2-0378-A52D
std::optional<AlarmError> timeRefusal(int hour, int minute, int days)
{
    const auto time = svc::AlarmTime::make(hour, minute, days);
    return time ? std::nullopt : std::optional(time.error());
}

// uses-cert: stamp GOLD 04C0-23A0-509A-60A0
TEST(Alarm, AcceptsTheEdgesOfTheTime)
{
    EXPECT_FALSE(refusal(at(0, 0, kMondayOnly)));
    EXPECT_FALSE(refusal(at(kLastHour, kLastMinute, kEveryDay)));
}

// uses-cert: stamp GOLD 3625-52BD-2815-E3EF
TEST(Alarm, RefusesAnHourOutOfRange)
{
    EXPECT_EQ(timeRefusal(kBelowZero, 0, kEveryDay), AlarmError::BadHour);
    EXPECT_EQ(timeRefusal(kHourAboveRange, 0, kEveryDay),
              AlarmError::BadHour);
}

// uses-cert: stamp GOLD 8A9E-937F-6F83-B463
TEST(Alarm, RefusesAMinuteOutOfRange)
{
    EXPECT_EQ(timeRefusal(0, kBelowZero, kEveryDay), AlarmError::BadMinute);
    EXPECT_EQ(timeRefusal(0, kMinuteAboveRange, kEveryDay),
              AlarmError::BadMinute);
}

// uses-cert: stamp GOLD B2F5-EAFC-BDFC-239A
TEST(Alarm, RefusesNoDayAndUnknownDays)
{
    EXPECT_EQ(timeRefusal(0, 0, kNoDay), AlarmError::BadDays);
    EXPECT_EQ(timeRefusal(0, 0, kDaysAboveRange), AlarmError::BadDays);
    EXPECT_EQ(timeRefusal(0, 0, kBelowZero), AlarmError::BadDays);
}

/// A spec that turns the radio on with that station.
// uses-cert: stamp GOLD 877B-BD80-3510-B432
AlarmSpec turnOn(std::optional<svc::TuneTarget> station)
{
    AlarmSpec spec;
    spec.station = station;
    return spec;
}

// uses-cert: stamp GOLD 8A24-F9A2-492E-43FB
TEST(Alarm, TurnsOnWithTheBeepWithoutAStation)
{
    // Decided with the app on 26/12: an alarm "on" with no preset rings
    // the beep (sveglie-timer-ora.md 6.1).
    EXPECT_FALSE(refusal(turnOn(std::nullopt)));
    EXPECT_FALSE(refusal(turnOn(svc::TuneTarget{kFmKhz})));
    EXPECT_FALSE(
        refusal(turnOn(svc::DabTarget{channelOf(kDabIndex)})));
}

// uses-cert: stamp GOLD 9696-D905-7499-1834
TEST(Alarm, RefusesAStationThatCannotBeTuned)
{
    EXPECT_EQ(refusal(turnOn(svc::TuneTarget{kFmOffRasterKhz})),
              AlarmError::BadStation);
    AlarmSpec off = turnOn(svc::TuneTarget{kFmOffRasterKhz});
    off.action = svc::AlarmAction::TurnOff;
    EXPECT_EQ(refusal(off), AlarmError::BadStation);
}

/// A spec with that sound and every other value accepted.
// uses-cert: stamp GOLD 674F-7384-1C44-0F54
AlarmSpec sounding(core::Level<core::ddB> volume,
                   core::Delay<svc::minute> duration,
                   core::Delay<core::s> fadeIn)
{
    AlarmSpec spec = turnOn(svc::TuneTarget{kFmKhz});
    spec.sound = *svc::AlarmSound::make(volume, duration, fadeIn);
    return spec;
}

/// Why the sound is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 25F1-0BCF-ABF2-DFE4
std::optional<AlarmError> soundRefusal(core::Level<core::ddB> volume,
                                       core::Delay<svc::minute> duration,
                                       core::Delay<core::s> fadeIn)
{
    const auto sound = svc::AlarmSound::make(volume, duration, fadeIn);
    return sound ? std::nullopt : std::optional(sound.error());
}

// uses-cert: stamp GOLD C494-794D-E303-9A78
TEST(Alarm, AcceptsTheEdgesOfTheSound)
{
    EXPECT_FALSE(refusal(sounding(kLowestVolume, kNoDuration, kNoFade)));
    EXPECT_FALSE(refusal(sounding(kLoudestVolume, kLongestMinutes,
                                  kLongestFadeSeconds)));
}

// uses-cert: stamp GOLD 6CE4-9836-180A-151A
TEST(Alarm, RefusesAVolumeOutOfRange)
{
    EXPECT_EQ(soundRefusal(kVolumeBelowRange, kNoDuration, kNoFade),
              AlarmError::BadVolume);
    EXPECT_EQ(soundRefusal(kVolumeAboveRange, kNoDuration, kNoFade),
              AlarmError::BadVolume);
}

// uses-cert: stamp GOLD EE0C-06F3-F305-261A
TEST(Alarm, AcceptsEveryVolumeOfTheRadio)
{
    for (const auto volume : {kTenthsVolume, kLoudestVolume}) {
        const auto alarm =
            Alarm::create(sounding(volume, kNoDuration, kNoFade));
        ASSERT_TRUE(alarm);
        EXPECT_EQ(alarm->spec().sound.volume.value(), volume);
    }
}

// uses-cert: stamp GOLD 6FD5-8E01-CA14-4718
TEST(Alarm, RefusesADurationOutOfRange)
{
    EXPECT_EQ(soundRefusal(kLoudestVolume, kNegativeDuration, kNoFade),
              AlarmError::BadDuration);
    EXPECT_EQ(soundRefusal(kLoudestVolume, kMinutesAboveRange, kNoFade),
              AlarmError::BadDuration);
}

// uses-cert: stamp GOLD 75FD-616A-D1EF-02C6
TEST(Alarm, RefusesAFadeInOutOfRange)
{
    EXPECT_EQ(soundRefusal(kLoudestVolume, kNoDuration, kNegativeFade),
              AlarmError::BadFadeIn);
    EXPECT_EQ(
        soundRefusal(kLoudestVolume, kNoDuration, kFadeAboveRangeSeconds),
        AlarmError::BadFadeIn);
}

// uses-cert: stamp GOLD BA62-2959-5D46-DCA4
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
// uses-cert: stamp GOLD F190-37C9-4452-A0D9
Alarm onDays(int daysMask)
{
    return *Alarm::create(at(kHour, kMinute, daysMask));
}

// uses-cert: stamp GOLD ECE4-96BB-EF01-E15C
TEST(Alarm, CountsNoMinuteAtItsOwnTime)
{
    EXPECT_EQ(onDays(kMondayOnly)
                  .timeUntil(localAt(svc::Weekday::Monday, kHour, kMinute)),
              core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD 6020-3EC9-D6DF-EE13
TEST(Alarm, WaitsAWholeWeekAfterItsOnlyMinute)
{
    EXPECT_EQ(
        onDays(kMondayOnly)
            .timeUntil(localAt(svc::Weekday::Monday, kHour, kMinute + 1)),
        core::convertTo<core::s>(kWeekMinutes - kOneMinute));
}

// uses-cert: stamp GOLD 5C57-317A-D83C-1DD5
TEST(Alarm, CountsAcrossTheEndOfSunday)
{
    EXPECT_EQ(onDays(kMondayOnly)
                  .timeUntil(localAt(kSunday, kLastHour, kLastMinute)),
              core::convertTo<core::s>(kMinutesFromSundayEnd));
}

// uses-cert: stamp GOLD 2AFB-E9E4-8BD7-BABC
TEST(Alarm, TakesTheNearestOfItsDays)
{
    EXPECT_EQ(onDays(kMondayAndSunday)
                  .timeUntil(localAt(kSaturday, kHour, kMinute)),
              core::convertTo<core::s>(kDayMinutes));
}

// uses-cert: stamp GOLD E8C7-D7C1-6287-49D2
TEST(Alarm, NeverFiresWhenDisabled)
{
    AlarmSpec spec = at(kHour, kMinute, kEveryDay);
    spec.state = svc::AlarmState::Disabled;
    EXPECT_FALSE(Alarm::create(spec)->timeUntil(
        localAt(svc::Weekday::Monday, kHour, kMinute)));
}

// uses-cert: stamp GOLD 1E90-D709-4CD4-62B5
TEST(Alarm, OccursOnItsDaysOnlyEvenWhenDisabled)
{
    AlarmSpec spec = at(kHour, kMinute, kMondayAndSunday);
    spec.state = svc::AlarmState::Disabled;
    const auto alarm = Alarm::create(spec);
    EXPECT_EQ(alarm->occursOn(svc::Weekday::Monday), svc::AlarmOccursOn::Yes);
    EXPECT_EQ(alarm->occursOn(kSunday), svc::AlarmOccursOn::Yes);
    EXPECT_EQ(alarm->occursOn(kSaturday), svc::AlarmOccursOn::No);
}

}  // namespace
