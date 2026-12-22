// uses-cert: stamp-file GOLD 980F-B9DD-0395-5C74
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
// uses-cert: stamp GOLD D1B5-603D-7BB4-4C4D
class JobsFixture : public ::testing::Test {
protected:
    /// One round of the loop, restore before sync.
    // uses-cert: stamp GOLD F040-6ACC-D9CB-75E0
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
// uses-cert: stamp GOLD A032-60CF-E3D3-935F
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
// uses-cert: stamp GOLD C2CA-9C45-8767-C7F8
TEST_F(JobsFixture, SupplyOffLeavesEveryPortAlone)
{
    round(kChoiceAt);

    EXPECT_EQ(resumeJob_.stage(), ResumeStage::WaitingAnalog);
    EXPECT_EQ(syncJob_.route(), RouteView::Pending);
    EXPECT_TRUE(rig_.board.log_.empty());
    EXPECT_TRUE(rig_.tuner.script().log.empty());
}

/// Switched on, the remembered source is routed once, with no other before.
// uses-cert: stamp GOLD 1FB9-0A6C-C1C4-73C9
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
// uses-cert: stamp GOLD 3AA8-41AA-B872-2578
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
// uses-cert: stamp GOLD 2E09-4F43-76F8-40CE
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
// uses-cert: stamp GOLD 8D9C-53F9-EC9A-48A2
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
