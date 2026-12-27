// uses-cert: stamp-file GOLD 3EBA-FC4F-E3D8-A349
/// @file
/// Tests of the works of the services loop.
#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "compose/playback_write_job.hpp"
#include "compose/resume_job.hpp"
#include "compose/source_sync_job.hpp"
#include "svc/playback_constants.hpp"
#include "instant_at.hpp"
#include "services_compose/compose_test_constants.hpp"
#include "services_compose/listening_rig.hpp"

namespace {

using compose::RouteView;
using compose_test::kAtBoot;
using compose_test::kChoiceAt;
using compose_test::kStationKhz;
using svc::AudioSource;
using svc::ResumeStage;
using svc_test::Call;
using test_time::at;

/// The three works over the wired rig, ticked as the loop does.
// uses-cert: stamp GOLD B37F-BB18-C904-5CB3
class JobsFixture : public ::testing::Test {
protected:
    /// One round of the loop, restore before sync.
    // uses-cert: stamp GOLD D13C-3FAA-0D65-3ABC
    void round(core::Delay<core::ms> since)
    {
        resumeJob_.tick(at(since));
        syncJob_.tick(at(since));
    }

    compose_test::ListeningRig rig_;
    compose::PlaybackWriteJob writeJob_{rig_.memory};
    compose::ResumeJob resumeJob_{rig_.resume};
    compose::SourceSyncJob syncJob_{rig_.selector, resumeJob_};
};

}  // namespace

/// A choice is written only after it has been quiet for long enough.
// uses-cert: stamp GOLD 011E-D91A-8623-84A4
TEST_F(JobsFixture, WritesTheChoiceWhenItIsDue)
{
    ASSERT_TRUE(rig_.memory.chooseVolume(compose_test::kChosenVolume,
                                         at(kChoiceAt)));

    writeJob_.tick(at(compose_test::kTooEarlyToWrite));
    EXPECT_EQ(rig_.kv.state().writes, 0U);
    writeJob_.tick(at(compose_test::kWriteDue));
    writeJob_.tick(at(compose_test::kWriteDue));

    EXPECT_EQ(rig_.kv.state().writes, 1U);
}

/// With the supply off nothing is asked of any port.
// uses-cert: stamp GOLD 6AE6-53AA-7BB6-19EC
TEST_F(JobsFixture, SupplyOffLeavesEveryPortAlone)
{
    round(kChoiceAt);

    EXPECT_EQ(resumeJob_.stage(), ResumeStage::WaitingAnalog);
    EXPECT_EQ(syncJob_.route(), RouteView::Pending);
    EXPECT_TRUE(rig_.board.log_.empty());
    EXPECT_TRUE(rig_.tuner.script().log.empty());
}

/// Switched on, the remembered source is routed once, with no other before.
// uses-cert: stamp GOLD C463-1650-4A25-6602
TEST_F(JobsFixture, SupplyOnRestoresTheRememberedSourceAndStation)
{
    ASSERT_TRUE(rig_.memory.chooseSource(AudioSource::Dab, at(kAtBoot)));
    ASSERT_TRUE(rig_.memory.chooseStation(
        core::Frequency<core::kHz>{kStationKhz}, at(kAtBoot)));
    rig_.board.analog_.on = true;

    round(kChoiceAt);

    EXPECT_EQ(resumeJob_.stage(), ResumeStage::Done);
    EXPECT_EQ(syncJob_.route(), RouteView::Routed);
    EXPECT_EQ(rig_.board.route_.routed,
              std::vector<AudioSource>{AudioSource::Dab});
    EXPECT_EQ(rig_.tuner.script().log,
              std::vector<std::string>{"tune 101500"});
}

/// Until the restore has chosen the source the selector is not synced.
// uses-cert: stamp GOLD 2962-6E40-B2C8-EACF
TEST_F(JobsFixture, NoSyncBeforeTheRestoreChoseTheSource)
{
    ASSERT_TRUE(rig_.memory.chooseSource(AudioSource::Dab, at(kAtBoot)));
    rig_.board.analog_.on = true;
    rig_.board.volume_.answer =
        std::unexpected(svc::VolumeError::NotReady);

    round(kChoiceAt);

    EXPECT_EQ(resumeJob_.stage(), ResumeStage::Source);
    EXPECT_EQ(syncJob_.route(), RouteView::Pending);
    EXPECT_TRUE(rig_.board.route_.routed.empty());
}

/// A failed sync is kept for the health card and tried at the next round.
// uses-cert: stamp GOLD 1A41-CF00-E353-6184
TEST_F(JobsFixture, FailedSyncIsReportedAndRetried)
{
    rig_.board.analog_.on = true;
    round(kChoiceAt);
    rig_.board.mute_.muteAnswer =
        std::unexpected(svc_test::SourceError::MuteFailed);
    rig_.board.analog_.epoch = rig_.board.analog_.epoch.next();

    syncJob_.tick(at(kChoiceAt));
    EXPECT_EQ(syncJob_.route(), RouteView::Failed);
    rig_.board.mute_.muteAnswer = {};
    syncJob_.tick(at(kChoiceAt));

    EXPECT_EQ(syncJob_.route(), RouteView::Routed);
}

/// Another task reads stage and route while the loop runs.
// uses-cert: stamp GOLD 2C2D-E15E-622B-785F
TEST_F(JobsFixture, StageAndRouteAreReadFromAnotherTask)
{
    rig_.board.analog_.on = true;
    std::atomic<bool> done{false};
    std::thread loop([&] {
        round(kChoiceAt);
        done = true;
    });

    while (!done) {
        static_cast<void>(resumeJob_.stage());
        static_cast<void>(syncJob_.route());
    }
    loop.join();

    EXPECT_EQ(resumeJob_.stage(), ResumeStage::Done);
}

/// After a power-up by an alarm the selector waits for the start-up
/// volume, as after any other, and nothing else is restored.
// uses-cert: stamp GOLD 8D25-C5B5-68B0-977E
TEST_F(JobsFixture, AnAlarmPowerUpSyncsAfterTheStartUpVolumeOnly)
{
    ASSERT_TRUE(rig_.memory.chooseStation(
        core::Frequency<core::kHz>{kStationKhz}, at(kAtBoot)));
    rig_.board.analog_.on = true;
    rig_.board.analog_.epoch =
        core::PowerEpoch::first().next(core::PoweredBy::Alarm);
    rig_.board.volume_.answer =
        std::unexpected(svc::VolumeError::NotReady);

    round(kChoiceAt);
    EXPECT_EQ(resumeJob_.stage(), ResumeStage::StartupVolume);
    EXPECT_EQ(syncJob_.route(), RouteView::Pending);
    rig_.board.volume_.answer = {};
    round(kChoiceAt + svc::kResumeRetry);

    EXPECT_EQ(resumeJob_.stage(), ResumeStage::Done);
    EXPECT_EQ(syncJob_.route(), RouteView::Routed);
    EXPECT_TRUE(rig_.tuner.script().log.empty());
}
