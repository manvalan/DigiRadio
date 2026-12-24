// uses-cert: stamp-file GOLD CBED-A879-78AA-DE5E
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
// uses-cert: stamp GOLD FEEB-08A4-C716-9AAB
struct EndedRig : RunnerRig {
    // uses-cert: stamp GOLD 1B29-E859-029F-190E
    EndedRig()
    {
        askAt(kAtOnce, kStart);
        tickAt(kTwoMinutesMs);
    }
};

// The switch-off mutes first; the volume goes back under the mute.
// uses-cert: stamp GOLD 3299-AB6F-90C4-3979
TEST(SleepEnd, AsksTheSwitchOffThenRestoresTheChosenVolume)
{
    EndedRig rig;
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kEnd, kRestore}));
    rig.tickAt(kTwoMinutesMs);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD B3CC-BCEB-D9E3-D1BB
TEST(SleepEnd, ACancelledSleepNeverEnds)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    rig.askAt(kOneMs, kCancel);
    rig.tickAt(kTwoMinutesMs);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD DD84-A772-E7B2-C6A3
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

// uses-cert: stamp GOLD F4D5-C7E5-A7D2-F30F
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
// uses-cert: stamp GOLD 1518-FC8E-16D5-1B37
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

// uses-cert: stamp GOLD 51DF-6BEA-F7D4-54A4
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
// uses-cert: stamp GOLD 7BA2-7DD2-4440-6BEA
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
