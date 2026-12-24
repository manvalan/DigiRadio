// uses-cert: stamp-file GOLD F229-EEA5-A19D-BA14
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

/// A sleep of two minutes half way through its fade out.
// uses-cert: stamp GOLD B4E9-4707-17C3-2A46
struct FadingRig : RunnerRig {
    // uses-cert: stamp GOLD C329-B5FF-ED8B-25AA
    FadingRig()
    {
        askAt(kAtOnce, kStart);
        tickAt(kHalfFadeAtMs);
        static_cast<void>(taken());
    }
};

// uses-cert: stamp GOLD 9445-291A-F390-FE46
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

// uses-cert: stamp GOLD E31B-1A72-0B43-242F
TEST(SleepRunner, IgnoresCancelAndYieldWhenIdle)
{
    RunnerRig rig;
    for (const auto& asked : {kCancel, kYield}) {
        rig.askAt(kAtOnce, asked);
        EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    }
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 4A42-526C-A64E-3081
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

// uses-cert: stamp GOLD AAF1-B45A-76C6-CCEC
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

// uses-cert: stamp GOLD F0CB-8D49-DD98-9FB5
TEST(SleepRunner, CancelDuringTheFadeRestoresAndWakes)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kCancel);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD 10A1-5E44-C8D5-F977
TEST(SleepRunner, StartDuringTheFadeRestoresAndRunsAgain)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kStart);
    EXPECT_EQ(rig.phase(), SleepPhase::Running);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD B42F-E7C5-DF21-8F41
TEST(SleepRunner, YieldDuringTheFadeGivesNoCommand)
{
    FadingRig rig;
    rig.askAt(kHalfFadeAtMs, kYield);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 5B9C-4298-AFA7-3B23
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

// uses-cert: stamp GOLD 46B6-0D37-A568-17B1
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

// uses-cert: stamp GOLD 50AA-1BA8-68E0-2E18
TEST(SleepRunner, CountsAFailedFadeStepAndTriesAgain)
{
    FadingRig rig;
    rig.board.state().volumeFailures = 1;
    rig.tickAt(kHalfFadeAtMs);
    rig.tickAt(kHalfFadeAtMs);
    EXPECT_EQ(rig.desk.status().failures, 1);
    EXPECT_EQ(rig.taken().size(), 2);
}

// uses-cert: stamp GOLD 039E-30A9-364D-53BE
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
// uses-cert: stamp GOLD E453-82CB-E3DC-5CD7
TEST(SleepRunner, PublishesTheChosenMinutes)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    EXPECT_EQ(rig.desk.status().chosen, kTwoMinutes.value());
    rig.askAt(kOneMs, kCancel);
    EXPECT_EQ(rig.desk.status().chosen, kNoMinutes);
}

}  // namespace
