// uses-cert: stamp-file GOLD 3A4E-843C-3A56-B825
/// @file
/// Tests of the states of the sleep: running, fading and requests.
#include <gtest/gtest.h>

#include "sleep_runner_rig.hpp"

namespace {

using namespace svc_test;
using svc::SleepPhase;
using Commands = std::vector<Command>;

const svc::SleepRequest kStart{svc::SleepStart{kTwoMinutes}};
const svc::SleepRequest kCancel{svc::SleepCancel{}};
const svc::SleepRequest kYield{svc::SleepYield{}};
const svc::SleepRequest kStop{svc::SleepStop{}};

/// A sleep of two minutes half way through its fade out.
// uses-cert: stamp GOLD 6D27-C062-3FF2-6F59
struct FadingRig : RunnerRig {
    // uses-cert: stamp GOLD 8AF3-40C6-0895-451E
    FadingRig()
    {
        askAt(kAtOnce, kStart);
        tickAt(kHalfFadeAtMs);
        static_cast<void>(taken());
    }
};

// uses-cert: stamp GOLD 6E3F-1698-3DBC-9440
TEST(SleepRunner, StartsAndRestartsWithoutCommands)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    EXPECT_EQ(rig.phase(), SleepPhase::Running);
    rig.askAt(kFadeStartsAtMs - kOneMs, kStart);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Running);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 6205-1FCF-48CC-E716
TEST(SleepRunner, IgnoresCancelAndYieldWhenIdle)
{
    RunnerRig rig;
    for (const auto& asked : {kCancel, kYield}) {
        rig.askAt(kAtOnce, asked);
        EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    }
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 5228-3D3B-2A40-CE98
TEST(SleepRunner, CancelAndYieldStopARunningSleepInSilence)
{
    RunnerRig rig;
    for (const auto& asked : {kCancel, kYield}) {
        rig.askAt(kAtOnce, kStart);
        EXPECT_EQ(rig.phase(), SleepPhase::Running);
        rig.askAt(kAtOnce, asked);
        EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    }
    rig.tickAt(kTwoMinutesMs);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD E566-D989-9582-5344
TEST(SleepRunner, FadesFromTheVolumeChosenAtEachTick)
{
    FadingRig rig;
    EXPECT_EQ(rig.phase(), SleepPhase::Fading);
    rig.choose(kFadeChoice);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Fading);
    EXPECT_EQ(rig.taken(),
              (Commands{{Order::Volume, kFadeChoiceAtHalf}}));
}

// uses-cert: stamp GOLD 455C-D42B-C14E-9DA8
TEST(SleepRunner, CancelDuringTheFadeRestoresAndWakes)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kCancel);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD 69EF-F3A7-619D-9D2B
TEST(SleepRunner, StartDuringTheFadeRestoresAndRunsAgain)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kStart);
    EXPECT_EQ(rig.phase(), SleepPhase::Running);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD 82FC-37F0-2E76-A567
TEST(SleepRunner, YieldDuringTheFadeGivesNoCommand)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kYield);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_TRUE(rig.taken().empty());
}

// The radio goes off under a mute: nothing may reopen the output.
// uses-cert: stamp GOLD A8EB-398D-E9E4-2748
TEST(SleepRunner, StopDuringTheFadeRestoresWithoutWaking)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kStop);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kRestore}));
    rig.tickAt(kTwoMinutesMs);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 499A-A4FB-F552-F7E3
TEST(SleepRunner, StopEndsAWakeStillRetrying)
{
    FadingRig rig;
    rig.board.state().leaveFailures = kThreeFailures;
    rig.askAt(kHalfFadeAtMs, kCancel);
    static_cast<void>(rig.taken());
    rig.askAt(kHalfFadeAtMs, kStop);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kRestore}));
}

// uses-cert: stamp GOLD 0F40-D9FE-6AD5-0A36
TEST(SleepRunner, WaitsForTheResumeBeforeFadingAgain)
{
    FadingRig rig;
    rig.board.state().leaveFailures = kThreeFailures;
    rig.askAt(kHalfFadeAtMs, kCancel);
    rig.tickAt(kHalfFadeAtMs);
    rig.askAt(kHalfFadeAtMs, kCancel);
    EXPECT_EQ(rig.phase(), SleepPhase::Resuming);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.desk.status().failures, kThreeFailures);
}

// uses-cert: stamp GOLD 6AA7-1FD2-8BB8-99D8
TEST(SleepRunner, IgnoresTheFadeWhileItIsResuming)
{
    FadingRig rig;
    rig.board.state().leaveFailures = kThreeFailures;
    rig.askAt(kHalfFadeAtMs, kStart);
    static_cast<void>(rig.taken());
    rig.tickAt(kHalfFadeAtMs + kTwoMinutesMs - kOneMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Resuming);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD 4861-DB64-AFBB-2AD6
TEST(SleepRunner, CountsAFailedFadeStepAndTriesAgain)
{
    FadingRig rig;
    rig.board.state().volumeFailures = 1;
    // Another chosen volume, so that the step has a new level to write.
    rig.choose(kFadeChoice);
    rig.tickAt(kHalfFadeAtMs);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_EQ(rig.desk.status().failures, 1);
    EXPECT_EQ(rig.taken().size(), 2);
}

// uses-cert: stamp GOLD BF0D-DA8F-C56B-F550
TEST(SleepRunner, PublishesTheSecondsLeftRoundedUp)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    rig.tickAt(kOneMs);
    EXPECT_EQ(rig.desk.status().remaining, kTwoMinutesLeft);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_EQ(rig.desk.status().remaining, kSecondsAtHalfFade);
}

// The status says the minutes chosen, until the sleep is given up.
// uses-cert: stamp GOLD 1FFA-8B0E-78BB-6F85
TEST(SleepRunner, PublishesTheChosenMinutes)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    EXPECT_EQ(rig.desk.status().chosen, kTwoMinutes.value());
    rig.askAt(kOneMs, kCancel);
    EXPECT_EQ(rig.desk.status().chosen, kNoMinutes);
}

/// The sound is held while the fade is under way, and only then.
// uses-cert: stamp GOLD A3FF-1458-1599-10D7
TEST(SleepRunner, HoldsTheSoundWhileFading)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    EXPECT_FALSE(rig.fading.held);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_TRUE(rig.fading.held);
    for (const auto& asked : {kCancel, kStop, kYield}) {
        rig.askAt(kAtOnce, kStart);
        rig.tickAt(kHalfFadeAtMs);
        rig.askAt(kHalfFadeAtMs, asked);
        EXPECT_FALSE(rig.fading.held);
    }
}

/// The end of the time releases the fade and keeps trying the volume that a
/// switch-off under way refuses.
// uses-cert: stamp GOLD EB31-AFB0-977E-D2C8
TEST(SleepRunner, TriesTheVolumeAgainWhenTheEndCannotRestoreIt)
{
    FadingRig rig;
    rig.board.state().volumeFailures = 1;
    rig.tickAt(kTwoMinutesMs);
    EXPECT_FALSE(rig.fading.held);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(),
              (Commands{kEnd, kRestore, kRestore, kLeave}));
}

/// Every write of a fade lowers: the level already there is not written.
// uses-cert: stamp GOLD CF8F-CA36-F628-2197
TEST(SleepRunner, WritesEachFadedLevelOnce)
{
    FadingRig rig;
    rig.tickAt(kHalfFadeAtMs);
    static_cast<void>(rig.taken());
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_TRUE(rig.taken().empty());
}

}  // namespace
