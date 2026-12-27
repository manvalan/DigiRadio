// uses-cert: stamp-file GOLD 79B6-5281-56C6-E84A
/// @file
/// Host tests of the ringing alarm: the ramp, the duration and the retry of
/// a volume that was not taken.

#include <gtest/gtest.h>

#include "alarm_session_test_constants.hpp"
#include "svc/alarm_session.hpp"

namespace {

using namespace alarm_test;
using Action = svc::SessionAction;

/// An alarm to -30 dB with that duration and fade.
// uses-cert: stamp GOLD A036-5AB3-6EC8-B13B
svc::AlarmSound soundOf(core::Delay<svc::minute> duration,
                        core::Delay<core::s> fade)
{
    return {kTargetLevel, *svc::AlarmDuration::make(duration),
            *svc::FadeIn::make(fade)};
}

/// The instant that much after the sound started.
// uses-cert: stamp GOLD 49DB-2E8F-B8DA-04E1
core::Instant<core::ms> at(core::Delay<core::ms> elapsed)
{
    return core::Instant<core::ms>{kSoundStart} + elapsed;
}

/// A station session of that sound.
// uses-cert: stamp GOLD 8433-35CD-9FB9-D828
svc::AlarmSession station(const svc::AlarmSound& sound)
{
    return {sound, svc::AlarmVoice::Station, at(kAtOnce)};
}

/// Expects the step to set that volume.
// uses-cert: stamp GOLD E7F0-19D4-8328-4349
void expectVolume(const svc::SessionStep& step, core::VolumeLevel level)
{
    EXPECT_EQ(step.action, Action::SetVolume);
    EXPECT_EQ(step.level, level);
}

}  // namespace

// uses-cert: stamp GOLD 99A7-1B4C-5744-D10F
TEST(AlarmSession, ClimbsFromTheStartToTheVolume)
{
    const auto session = station(soundOf(kForever, kShortFade));
    expectVolume(session.advance(at(kAtOnce)), kRampStartLevel);
    expectVolume(session.advance(at(kHalfFade)), kHalfWayLevel);
    expectVolume(session.advance(at(kFullFade)), kTargetLevel);
}

// uses-cert: stamp GOLD A85C-1515-D905-EB1C
TEST(AlarmSession, NeverGoesDownNorAboveTheVolume)
{
    auto session = station(soundOf(kForever, kShortFade));
    core::VolumeLevel last = kRampStartLevel;
    for (auto elapsed = kAtOnce; elapsed <= kEndOfMinute;
         elapsed = elapsed + kRampStep) {
        const auto step = session.advance(at(elapsed));
        if (step.action == Action::SetVolume) {
            EXPECT_GE(step.level.value(), last.value());
            last = step.level;
            session.confirm(step.level);
        }
    }
    EXPECT_EQ(last, kTargetLevel);
}

// uses-cert: stamp GOLD 85E3-9B4B-47DA-F7AA
TEST(AlarmSession, AsksAgainTheVolumeThatWasNotTaken)
{
    auto session = station(soundOf(kForever, kShortFade));
    expectVolume(session.advance(at(kHalfFade)), kHalfWayLevel);
    expectVolume(session.advance(at(kHalfFade)), kHalfWayLevel);
    session.confirm(kHalfWayLevel);
    EXPECT_EQ(session.advance(at(kHalfFade)).action, Action::Nothing);
}

// uses-cert: stamp GOLD C0F7-94BA-9FC0-A405
TEST(AlarmSession, FinishesAtItsDuration)
{
    auto session = station(soundOf(kOneMinute, kShortFade));
    session.confirm(kTargetLevel);
    EXPECT_EQ(session.advance(at(kJustBeforeMinute)).action,
              Action::Nothing);
    EXPECT_EQ(session.advance(at(kEndOfMinute)).action, Action::Finished);
}

// uses-cert: stamp GOLD 36C7-B8C0-D639-ECB2
TEST(AlarmSession, FinishesEvenWhileStillClimbing)
{
    const auto session = station(soundOf(kOneMinute, kLongFade));
    EXPECT_EQ(session.advance(at(kJustBeforeMinute)).action,
              Action::SetVolume);
    EXPECT_EQ(session.advance(at(kEndOfMinute)).action, Action::Finished);
}

// uses-cert: stamp GOLD 505D-4FA6-865F-71EF
TEST(AlarmSession, AStationWithNoDurationStaysOn)
{
    auto session = station(soundOf(kForever, kShortFade));
    session.confirm(kTargetLevel);
    EXPECT_EQ(session.advance(at(kADayLater)).action, Action::Nothing);
}

// uses-cert: stamp GOLD B18B-8287-F514-07BA
TEST(AlarmSession, WithNoFadeStartsAtTheVolume)
{
    const auto session = station(soundOf(kForever, kNoFade));
    expectVolume(session.advance(at(kAtOnce)), kTargetLevel);
}

// uses-cert: stamp GOLD A3B1-9F33-54E5-4589
TEST(AlarmSession, AVolumeBelowTheStartIsTakenAtOnce)
{
    auto sound = soundOf(kForever, kShortFade);
    sound.volume = kLowTargetLevel;
    expectVolume(station(sound).advance(at(kAtOnce)), kLowTargetLevel);
}

// uses-cert: stamp GOLD 758D-9F1E-DEF4-F388
TEST(AlarmSession, ABeepWithNoDurationStopsByItself)
{
    svc::AlarmSession session{soundOf(kForever, kNoFade),
                              svc::AlarmVoice::Beep, at(kAtOnce)};
    session.confirm(kTargetLevel);
    EXPECT_EQ(session.advance(at(kJustBeforeBeepEnd)).action,
              Action::Nothing);
    EXPECT_EQ(session.advance(at(kEndOfBeep)).action, Action::Finished);
}

// uses-cert: stamp GOLD 4A87-CE54-BF70-877F
TEST(AlarmSession, ABeepWithADurationLastsThat)
{
    const svc::AlarmSession session{soundOf(kOneMinute, kNoFade),
                                    svc::AlarmVoice::Beep, at(kAtOnce)};
    EXPECT_EQ(session.advance(at(kEndOfMinute)).action, Action::Finished);
}
