// uses-cert: stamp-file GOLD CB77-DE60-4AA2-77EF
/// @file
/// Host tests of the job: when it arms, what it does with a touch and with
/// lost edges, and the report read from another thread (also under TSan).

#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "boot/boot_constants.hpp"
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
