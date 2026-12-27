// uses-cert: stamp-file GOLD 63E5-8271-FF9B-4333
/// @file
/// Host tests of the job: when it arms, what it does with a touch and with
/// lost edges, and the report read from another thread (also under TSan).

#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "boot/boot_constants.hpp"
#include "boot/recovery_button_timeline.hpp"
#include "button_job_rig.hpp"

using boot::ButtonLevel;
using button::ToggleOutcome;
using button_test::JobRig;
using namespace button_test;

namespace {

/// The calls of a touch.
using Calls = std::vector<std::string>;

/// The end of the recovery window, in ms.
constexpr std::int64_t kWindowMs = boot::kRecoveryWindow.value();

/// The latest a recovery hold can end, from the boot, in ms.
constexpr std::int64_t kSamplingLimitMs =
    boot::kRecoverySamplingLimit.value();

/// A long press from that time, and a round once it has settled.
// uses-cert: stamp GOLD CB37-7CBE-823C-BD02
void longPressAt(JobRig& rig, std::int64_t ms)
{
    rig.edges.edge(ms, ButtonLevel::Pressed);
    rig.edges.edge(ms + kFirstLongMs, ButtonLevel::Released);
    rig.tickAt(ms + kFirstLongMs + kSettleMs);
}

/// A burst of bounces, more than the ring holds, from that time.
// uses-cert: stamp GOLD 7BDB-8C6F-1C96-4485
void bounce(JobRig& rig, std::int64_t fromMs)
{
    for (std::size_t at = 0; at < kBurstEdges; ++at) {
        rig.edges.edge(fromMs, at % 2 == 0 ? ButtonLevel::Pressed
                                           : ButtonLevel::Released);
    }
}

/// What the recovery decides for a press held from power on for that long.
// uses-cert: stamp GOLD 38EE-144B-4E05-C368
boot::ButtonAction recoveryOf(std::int64_t heldMs)
{
    boot::RecoveryButtonTimeline timeline{boot::kRecoveryWindow,
                                          boot::kRecoveryHold};
    for (core::Delay<core::ms> at{0};
         at < boot::kRecoverySamplingLimit; at = at + boot::kButtonPoll) {
        timeline.sample(at, at.value() < heldMs ? ButtonLevel::Pressed
                                                : ButtonLevel::Released);
        if (timeline.action() != boot::ButtonAction::Waiting) {
            break;
        }
    }
    return timeline.action();
}

/// Ticks the job from power on with the key held that long, then released,
/// with the interrupt seeing the release.
// uses-cert: stamp GOLD A115-679B-E188-570F
void holdFromPowerOn(JobRig& rig, std::int64_t heldMs)
{
    rig.job.start(rig.key);
    rig.key.level = ButtonLevel::Pressed;
    for (std::int64_t at = 0; at < heldMs; at += kTickMs) {
        rig.tickAt(at);
    }
    EXPECT_EQ(rig.edges.arms, 0);
    rig.key.level = ButtonLevel::Released;
    rig.edges.edge(heldMs, ButtonLevel::Released);
    rig.tickAt(heldMs + kTickMs);
    rig.tickAt(heldMs + kRoundMs + kSecondPressAtMs);
}

/// What the recovery decides of a press held between the two instants.
// uses-cert: stamp GOLD 568D-9040-7511-B684
boot::ButtonAction recoveryOfPress(std::int64_t fromMs, std::int64_t toMs)
{
    boot::RecoveryButtonTimeline timeline{boot::kRecoveryWindow,
                                          boot::kRecoveryHold};
    for (core::Delay<core::ms> at{0};
         at < boot::kRecoverySamplingLimit; at = at + boot::kButtonPoll) {
        const bool held = at.value() >= fromMs && at.value() < toMs;
        timeline.sample(at, held ? ButtonLevel::Pressed
                                 : ButtonLevel::Released);
        if (timeline.action() != boot::ButtonAction::Waiting) {
            break;
        }
    }
    return timeline.action();
}

/// Ticks the job from power on with the key pressed between the two
/// instants, the interrupt seeing both edges once it is armed.
// uses-cert: stamp GOLD 63B8-1E01-9FA0-9D4B
void pressFromTo(JobRig& rig, std::int64_t fromMs, std::int64_t toMs)
{
    rig.job.start(rig.key);
    for (std::int64_t at = 0; at < toMs; at += kTickMs) {
        rig.key.level =
            at >= fromMs ? ButtonLevel::Pressed : ButtonLevel::Released;
        rig.tickAt(at);
    }
    rig.edges.edge(fromMs, ButtonLevel::Pressed);
    rig.key.level = ButtonLevel::Released;
    rig.edges.edge(toMs, ButtonLevel::Released);
    rig.tickAt(toMs + kTickMs);
    rig.tickAt(toMs + kRoundMs + kSecondPressAtMs);
}

}  // namespace

// uses-cert: stamp GOLD F8D7-9B8F-C70C-0A6E
TEST(ButtonJob, ArmsNothingBeforeTheBootIsComplete)
{
    JobRig rig;

    rig.tickAt(kRunningMs);

    EXPECT_EQ(rig.edges.arms, 0);
}

// uses-cert: stamp GOLD E557-053C-8EE2-CBC3
TEST(ButtonJob, ArmsOnlyOnceTheRecoveryWindowIsOver)
{
    JobRig rig;
    rig.job.start(rig.key);

    rig.tickAt(kWindowMs - 1);
    EXPECT_EQ(rig.edges.arms, 0);
    EXPECT_FALSE(rig.job.armed());
    rig.tickAt(kWindowMs);
    rig.tickAt(kWindowMs + kTickMs);

    EXPECT_EQ(rig.edges.arms, 1);
    EXPECT_TRUE(rig.job.armed());
}

// uses-cert: stamp GOLD 8DDC-9272-0A5E-5904
TEST(ButtonJob, ArmsOnlyAfterTheButtonReadsReleased)
{
    JobRig rig;
    rig.key.level = ButtonLevel::Pressed;
    rig.run();
    EXPECT_EQ(rig.edges.arms, 0);

    rig.key.level = ButtonLevel::Released;
    rig.tickAt(kRunningMs + kTickMs);

    EXPECT_EQ(rig.edges.arms, 1);
}

// uses-cert: stamp GOLD B2BD-E14F-AE53-01B6
TEST(ButtonJob, TriesAgainWhenArmingFails)
{
    JobRig rig;
    rig.edges.broken = true;
    rig.run();
    EXPECT_FALSE(rig.job.armed());
    rig.edges.broken = false;

    rig.tickAt(kRunningMs + kTickMs);
    rig.tickAt(kRunningMs + 2 * kTickMs);

    EXPECT_EQ(rig.edges.arms, 2);
}

// uses-cert: stamp GOLD 334F-3FEA-72D9-77B6
TEST(ButtonJob, ATouchActsOnceAndIsReported)
{
    JobRig rig;
    rig.run();

    rig.touchAt(kRunningMs + kTickMs);
    rig.tickAt(kRunningMs + kRoundMs + kSecondPressAtMs);

    EXPECT_EQ(rig.log, Calls{"start"});
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::TurnedOn);
    EXPECT_EQ(rig.job.overflows(), 0U);
}

// uses-cert: stamp GOLD 879A-71C5-2699-2477
TEST(ButtonJob, APressTooLongForATouchDoesNothing)
{
    JobRig rig;
    rig.run();

    rig.edges.edge(kRunningMs, ButtonLevel::Pressed);
    rig.edges.edge(kRunningMs + kFirstIgnoredMs, ButtonLevel::Released);
    rig.tickAt(kRunningMs + kFirstIgnoredMs + kSettleMs);

    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::None);
}

// uses-cert: stamp GOLD 00AF-F1A3-32FB-ED77
TEST(ButtonJob, LostEdgesAreNoTouchAndAreCounted)
{
    JobRig rig;
    rig.run();

    bounce(rig, kRunningMs);
    rig.tickAt(kRunningMs + kTickMs);

    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.job.overflows(), 1U);
}

// uses-cert: stamp GOLD AEBF-5871-C510-6A4A
TEST(ButtonJob, AfterLostEdgesItWaitsForAQuietRelease)
{
    JobRig rig;
    rig.run();
    bounce(rig, kRunningMs);
    rig.key.level = ButtonLevel::Pressed;
    std::int64_t round = kRunningMs;
    rig.tickAt(round += kTickMs);
    rig.tickAt(round += kTickMs);

    rig.key.level = ButtonLevel::Released;
    rig.edges.edge(round, ButtonLevel::Released);
    rig.tickAt(round += kTickMs);
    EXPECT_TRUE(rig.log.empty());
    rig.tickAt(round += kTickMs);
    rig.touchAt(kRunningMs + kSecondPressAtMs);

    EXPECT_EQ(rig.log, Calls{"start"});
}

// uses-cert: stamp GOLD 6E8E-087C-1661-C91A
TEST(ButtonJob, TheReportIsReadWhileTheLoopTicks)
{
    JobRig rig;
    rig.run();
    std::atomic<bool> done{false};
    std::thread health{[&] {
        while (!done) {
            static_cast<void>(rig.job.lastOutcome());
            static_cast<void>(rig.job.overflows());
        }
    }};

    for (std::int64_t round = 1; round <= kRaceRounds; ++round) {
        rig.touchAt(kRunningMs + round * kSecondPressAtMs);
    }
    done = true;
    health.join();

    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::TurnedOn);
}

// uses-cert: stamp GOLD E20C-2BD1-8944-42EA
TEST(ButtonJob, HeldTwelveSecondsFromPowerOnIsTheRecoveryAndNoTouch)
{
    JobRig rig;

    EXPECT_EQ(recoveryOf(kHeldFromPowerMs), boot::ButtonAction::GoToSafe);
    holdFromPowerOn(rig, kHeldFromPowerMs);

    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::None);
}

// uses-cert: stamp GOLD 1372-05F8-B752-DA46
TEST(ButtonJob, ReleasedJustBeforeTheRecoveryHoldIsNoTouchEither)
{
    JobRig rig;

    EXPECT_NE(recoveryOf(kAlmostRecoveryMs), boot::ButtonAction::GoToSafe);
    holdFromPowerOn(rig, kAlmostRecoveryMs);

    EXPECT_TRUE(rig.log.empty());
}

/// A press begun as the recovery window closes and let go just before its
/// hold completes is neither the recovery nor a touch.
// uses-cert: stamp GOLD 014B-D968-6C33-49EF
TEST(ButtonJob, APressBegunLateInTheWindowAndLetGoEarlyIsNoTouch)
{
    JobRig rig;

    EXPECT_NE(recoveryOfPress(kLateStartMs, kLateAlmostEndMs),
              boot::ButtonAction::GoToSafe);
    pressFromTo(rig, kLateStartMs, kLateAlmostEndMs);

    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::None);
}

/// The same press held to the end is the recovery, and still no touch.
// uses-cert: stamp GOLD 08E1-C43D-452C-C043
TEST(ButtonJob, APressBegunLateInTheWindowAndHeldIsTheRecoveryOnly)
{
    JobRig rig;

    EXPECT_EQ(recoveryOfPress(kLateStartMs, kLateRecoveryEndMs),
              boot::ButtonAction::GoToSafe);
    pressFromTo(rig, kLateStartMs, kLateRecoveryEndMs);

    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::None);
}

/// A long press asks the light sleep and toggles nothing (P2).
// uses-cert: stamp GOLD C2D2-8D28-29D8-C79A
TEST(ButtonJob, ALongPressAsksTheSleep)
{
    JobRig rig;
    rig.run();

    longPressAt(rig, kRunningMs);

    EXPECT_EQ(rig.log, Calls{"sleep"});
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::None);
}

/// A refused sleep is kept by its owner: the touch outcome stays.
// uses-cert: stamp GOLD 13DA-F674-341F-7157
TEST(ButtonJob, ARefusedSleepLeavesTheTouchOutcome)
{
    JobRig rig;
    rig.run();
    rig.touchAt(kRunningMs);
    rig.sleep.answer = std::unexpected{power::SleepRefusal::TrialImage};

    longPressAt(rig, kRunningMs + kSecondPressAtMs);

    EXPECT_EQ(rig.log, (Calls{"start", "sleep"}));
    EXPECT_EQ(rig.job.lastOutcome(), ToggleOutcome::TurnedOn);
}

/// A long press begun before the recovery hold could have ended, from the
/// boot, never asks the sleep (P2, condition of F).
// uses-cert: stamp GOLD 0E9A-FB23-1618-DC31
TEST(ButtonJob, ALongPressBegunBeforeTheSamplingLimitAsksNothing)
{
    JobRig rig;
    rig.job.start(rig.key);
    rig.tickAt(kWindowMs);

    longPressAt(rig, kSamplingLimitMs - 1);

    EXPECT_TRUE(rig.log.empty());
}

/// One begun at that limit asks it.
// uses-cert: stamp GOLD 0F2A-290D-0D50-40F1
TEST(ButtonJob, ALongPressBegunAtTheSamplingLimitAsksTheSleep)
{
    JobRig rig;
    rig.job.start(rig.key);
    rig.tickAt(kWindowMs);

    longPressAt(rig, kSamplingLimitMs);

    EXPECT_EQ(rig.log, Calls{"sleep"});
}
