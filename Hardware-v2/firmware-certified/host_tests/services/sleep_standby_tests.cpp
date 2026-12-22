// uses-cert: stamp-file GOLD 59BD-9116-7236-EBDD
/// @file
/// Tests of the states of the sleep at and after the end of its time.
#include <gtest/gtest.h>

#include "sleep_runner_rig.hpp"

namespace {

using namespace svc_test;
using svc::SleepPhase;
using Commands = std::vector<Command>;

const svc::SleepRequest kStart{svc::SleepStart{kTwoMinutes}};
const svc::SleepRequest kShortStart{svc::SleepStart{kShortestSleep}};
const svc::SleepRequest kCancel{svc::SleepCancel{}};
const svc::SleepRequest kWake{svc::SleepWake{}};
const svc::SleepRequest kYield{svc::SleepYield{}};

/// A sleep of two minutes that has just ended.
// uses-cert: stamp GOLD CB5E-C69D-4CFA-5C05
struct EndedRig : RunnerRig {
    /// Ends it, with that many standby commands failing.
    // uses-cert: stamp GOLD 4C83-5D26-38DB-D146
    explicit EndedRig(std::size_t enterFailures = 0)
    {
        board.state().enterFailures = enterFailures;
        askAt(kAtOnce, kStart);
        tickAt(kTwoMinutesMs);
    }
};

// uses-cert: stamp GOLD 40ED-4E3C-53C4-E821
TEST(SleepStandby, EntersStandbyThenRestoresTheChosenVolume)
{
    EndedRig rig;
    EXPECT_EQ(rig.phase(), SleepPhase::Standby);
    EXPECT_EQ(rig.taken(), (Commands{kEnter, kRestore}));
}

// uses-cert: stamp GOLD 3467-75C5-6C99-F4F3
TEST(SleepStandby, CancelDoesNotWake)
{
    EndedRig rig;
    static_cast<void>(rig.taken());
    rig.askAt(kTwoMinutesMs, kCancel);
    EXPECT_EQ(rig.phase(), SleepPhase::Standby);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 1E28-2267-946F-0DA2
TEST(SleepStandby, WakeRestoresAndLeaves)
{
    EndedRig rig;
    static_cast<void>(rig.taken());
    rig.askAt(kTwoMinutesMs, kWake);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD 09DE-D9B5-D4B0-196A
TEST(SleepStandby, StartWakesAndCountsAgain)
{
    EndedRig rig;
    static_cast<void>(rig.taken());
    rig.askAt(kTwoMinutesMs, kStart);
    EXPECT_EQ(rig.phase(), SleepPhase::Running);
    EXPECT_EQ(rig.taken(), (Commands{kRestore, kLeave}));
}

// uses-cert: stamp GOLD 92AB-2191-DA78-3E01
TEST(SleepStandby, YieldAndAnalogOffEndItWithNoCommand)
{
    EndedRig yielded;
    static_cast<void>(yielded.taken());
    yielded.askAt(kTwoMinutesMs, kYield);
    EXPECT_EQ(yielded.phase(), SleepPhase::Idle);
    EXPECT_TRUE(yielded.taken().empty());
    EndedRig off;
    static_cast<void>(off.taken());
    off.board.state().analogOn = false;
    off.tickAt(kTwoMinutesMs);
    EXPECT_EQ(off.phase(), SleepPhase::Idle);
    EXPECT_TRUE(off.taken().empty());
}

// uses-cert: stamp GOLD 9222-AD70-0726-4B49
TEST(SleepStandby, GivesNoCommandWhenTheSupplyIsOffAtTheEnd)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kStart);
    rig.board.state().analogOn = false;
    rig.tickAt(kHalfFadeAtMs);
    rig.tickAt(kTwoMinutesMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Idle);
    EXPECT_TRUE(rig.taken().empty());
}

// uses-cert: stamp GOLD 1C69-7426-4FDC-06BB
TEST(SleepStandby, RetriesUntilStandbyIsEntered)
{
    EndedRig rig(kThreeFailures);
    rig.tickAt(kTwoMinutesMs);
    rig.tickAt(kTwoMinutesMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Silencing);
    EXPECT_EQ(rig.desk.status().failures, kThreeFailures);
    EXPECT_EQ(rig.taken(), (Commands{kEnter, kEnter, kEnter}));
    rig.tickAt(kTwoMinutesMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Standby);
}

// uses-cert: stamp GOLD EAA7-0010-4B5D-EA43
TEST(SleepStandby, RequestsInterruptTheRetries)
{
    EndedRig woken(kThreeFailures);
    woken.askAt(kTwoMinutesMs, kWake);
    EXPECT_EQ(woken.phase(), SleepPhase::Idle);
    EndedRig cancelled(kThreeFailures);
    cancelled.askAt(kTwoMinutesMs, kCancel);
    EXPECT_EQ(cancelled.phase(), SleepPhase::Idle);
    EndedRig restarted(kThreeFailures);
    restarted.askAt(kTwoMinutesMs, kStart);
    EXPECT_EQ(restarted.phase(), SleepPhase::Running);
    EndedRig yielded(kThreeFailures);
    yielded.askAt(kTwoMinutesMs, kYield);
    EXPECT_EQ(yielded.phase(), SleepPhase::Idle);
}

// uses-cert: stamp GOLD CAC3-44FB-52F1-7F4D
TEST(SleepStandby, KeepsTheDeadlineWhileTheWakeStillRetries)
{
    EndedRig rig;
    rig.board.state().leaveFailures = kManyFailures;
    rig.askAt(kTwoMinutesMs, kShortStart);
    EXPECT_EQ(rig.phase(), SleepPhase::Resuming);
    static_cast<void>(rig.taken());
    rig.board.state().enterFailures = 1;
    rig.tickAt(kTwoMinutesMs + kOneMinuteMs);
    EXPECT_EQ(rig.phase(), SleepPhase::Silencing);
    EXPECT_EQ(rig.taken(), (Commands{kEnter}));
}

// uses-cert: stamp GOLD 5B54-4EE5-A9C9-43D9
TEST(SleepStandby, FadesTickByTickDownToSilence)
{
    RunnerRig rig;
    rig.askAt(kAtOnce, kShortStart);
    for (auto after = kTickMs; after < kOneMinuteMs; after = after + kTickMs) {
        rig.tickAt(after);
    }
    const auto faded = rig.taken();
    EXPECT_LE(faded.back().volume, kNearlySilent);
    rig.tickAt(kOneMinuteMs);
    EXPECT_EQ(rig.taken(), (Commands{kEnter, kRestore}));
    EXPECT_EQ(rig.phase(), SleepPhase::Standby);
}

// C12: the faded volume must never become the remembered one.
// uses-cert: stamp GOLD D186-08CE-5141-A2D3
TEST(SleepStandby, NeverMakesTheFadedVolumeTheRememberedOne)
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
