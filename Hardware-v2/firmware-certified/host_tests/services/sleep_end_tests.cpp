// uses-cert: stamp-file GOLD 6092-B37C-AAB9-B3CD
/// @file
/// Tests of the end of a sleep: the ordered switch-off, then the volume.
#include <gtest/gtest.h>

#include "sleep_runner_rig.hpp"

namespace {

using namespace svc_test;
using svc::SleepPhase;
using Commands = std::vector<Command>;

const svc::SleepRequest kStart{svc::SleepStart{kTwoMinutes}};
const svc::SleepRequest kShortStart{svc::SleepStart{kShortestSleep}};
const svc::SleepRequest kCancel{svc::SleepCancel{}};

/// A sleep of two minutes that has just ended.
// uses-cert: stamp GOLD 1FA6-4A87-6C7B-16CE
struct EndedRig : RunnerRig {
    // uses-cert: stamp GOLD 9681-F67A-350C-2102
    EndedRig()
    {
        askAt(kAtOnce, kStart);
        tickAt(kTwoMinutesMs);
    }
};

// The switch-off mutes first; the volume goes back under the mute.
// uses-cert: stamp GOLD 68E1-FC0D-B10B-A883
TEST(SleepEnd, AsksTheSwitchOffThenRestoresTheChosenVolume)
{
    EndedRig rig;
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kEnd, kRestore}));
    rig.tickAt(kTwoMinutesMs);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 0D8B-927C-E4FD-7F7B
TEST(SleepEnd, ACancelledSleepNeverEnds)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    rig.askAt(kOneMs, kCancel);
    rig.tickAt(kTwoMinutesMs);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD B690-FD1B-6C09-14AC
TEST(SleepEnd, GivesNoCommandWhenTheSupplyIsOffAtTheEnd)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    rig.board.state().analogOn = false;
    rig.tickAt(kHalfFadeAtMs);
    rig.tickAt(kTwoMinutesMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 2892-38F8-F67A-2DEB
TEST(SleepEnd, CountsAVolumeThatDidNotGoBack)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    rig.board.state().volumeFailures = 1;
    rig.tickAt(kTwoMinutesMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.desk.status().failures, 1U);
}

// A start whose wake still fails keeps its own deadline.
// uses-cert: stamp GOLD C8FD-2A35-2C07-D7AF
TEST(SleepEnd, KeepsTheDeadlineWhileTheWakeStillRetries)
{
    EndedRig rig;
    rig.askAt(kTwoMinutesMs, kStart);
    rig.tickAt(kTwoMinutesMs + kHalfFadeAtMs);
    rig.board.state().leaveFailures = kManyFailures;
    rig.askAt(kTwoMinutesMs + kHalfFadeAtMs, kShortStart);
    EXPECT_EQ(rig.phase(), SleepPhase::Resuming);
    static_cast<void>(rig.taken());
    rig.tickAt(kTwoMinutesMs + kHalfFadeAtMs + kOneMinuteMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kEnd, kRestore}));
}

// uses-cert: stamp GOLD 9FAB-242B-E021-802F
TEST(SleepEnd, FadesTickByTickDownToSilence)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kShortStart);
    for (auto after = kTickMs; after < kOneMinuteMs; after = after + kTickMs) {
        rig.tickAt(after);
    }
    const auto faded = rig.taken();
    EXPECT_LE(faded.back().volume, kNearlySilent);
    rig.tickAt(kOneMinuteMs);
    EXPECT_EQ(rig.taken(), (Commands{kEnd, kRestore}));
}

// C12: the faded volume must never become the remembered one.
// uses-cert: stamp GOLD C70D-2993-165E-16F1
TEST(SleepEnd, NeverMakesTheFadedVolumeTheRememberedOne)
{
    RunnerRig rig;
    rig.choose(kSoftChoice);
    rig.askAt(kAtOnce, kShortStart);
    for (auto after = kTickMs; after <= kOneMinuteMs;
         after = after + kTickMs) {
        rig.tickAt(after);
        static_cast<void>(rig.memory.tick(kStartMs + after));
    }
    EXPECT_EQ(rig.memory.current().volume(), kSoftChoice);
    EXPECT_EQ(rig.store.state().writes, 1);
    svc::PlaybackMemory rebooted(rig.store);
    ASSERT_TRUE(rebooted.load());
    EXPECT_EQ(rebooted.current().volume(), kSoftChoice);
}

}  // namespace
