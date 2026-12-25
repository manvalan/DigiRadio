// uses-cert: stamp-file GOLD D08C-15B0-53B6-A8CA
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

}  // namespace

// uses-cert: stamp GOLD F8D7-9B8F-C70C-0A6E
TEST(ButtonJob, ArmsNothingBeforeTheBootIsComplete)
{
    JobRig rig;

    rig.tickAt(kRunningMs);

    EXPECT_EQ(rig.edges.arms, 0);
}

// uses-cert: stamp GOLD 9C17-CB53-AB40-9E68
TEST(ButtonJob, ArmsOnlyOnceTheRecoveryWindowIsOver)
{
    JobRig rig;
    rig.job.start(rig.key);

    rig.tickAt(kWindowMs - 1);
    EXPECT_EQ(rig.edges.arms, 0);
    rig.tickAt(kWindowMs);
    rig.tickAt(kWindowMs + kTickMs);

    EXPECT_EQ(rig.edges.arms, 1);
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

// uses-cert: stamp GOLD BF48-0EA1-F572-721F
TEST(ButtonJob, TriesAgainWhenArmingFails)
{
    JobRig rig;
    rig.edges.broken = true;
    rig.run();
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
