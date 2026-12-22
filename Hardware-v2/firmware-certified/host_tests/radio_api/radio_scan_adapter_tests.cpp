// uses-cert: stamp-file GOLD DAA7-52AB-0B80-E847
/// @file
/// Host tests of the scan ports over a fake queue and the real scan data.

#include <gtest/gtest.h>

#include "fake_radio_command_queue.hpp"
#include "fake_radio_time.hpp"
#include "radio/scan_box.hpp"
#include "radio_api/radio_scan_adapter.hpp"
#include "radio_api/scan_limit_constants.hpp"
#include "radio_api_test_constants.hpp"

namespace {

using api::TunerBand;

/// The adapter over a queue that accepts and a box the test fills.
// uses-cert: stamp GOLD 94D9-3967-14D8-70CF
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_api::ScanCall scans{{queue, box, time, time}};
    radio_api::RadioScanAdapter adapter{scans};

    /// The request of the last StartScan.
    // uses-cert: stamp GOLD 12B5-A6A0-5199-6EBA
    radio::ScanRequest started() const
    {
        return std::get<radio::command::StartScan>(queue.commands.front())
            .request;
    }

    /// Publishes an ended operation with one FM station.
    // uses-cert: stamp GOLD 8AA2-4093-5C1E-921B
    void publish(const radio::ScanRequest& request,
                 const radio::ScanOutcome& outcome)
    {
        box.begin(request);
        const core::Frequency<core::kHz> khz{radio_api_test::kFmKhz};
        box.add(radio::FoundFm{.frequency = *radio::FmFrequency::make(khz)});
        box.finish(outcome);
    }
};

/// A Find that stopped on the first station.
constexpr radio::ScanOutcome kMatched{.tally = {.steps = 1, .match = 0}};

// uses-cert: stamp GOLD AA8A-41EA-1EFB-FF96
TEST(RadioScanAdapter, asksAFullFmScanWithItsBudget)
{
    Rig rig;
    rig.publish({}, {});

    const auto list = rig.adapter.scanBand(TunerBand::Fm);

    ASSERT_TRUE(list);
    EXPECT_EQ(list->fm.size(), 1U);
    EXPECT_EQ(list->completeness, api::ListCompleteness::Complete);
    EXPECT_EQ(rig.started().budget, radio_api::kFullFmLimits.budget);
    EXPECT_EQ(rig.started().band, radio::Band::Fm);
}

// uses-cert: stamp GOLD CF25-2A5B-61C5-0BB8
TEST(RadioScanAdapter, saysWhenTheListIsPartial)
{
    Rig rig;
    rig.publish({}, {.completeness = radio::ScanCompleteness::Incomplete});

    const auto list = rig.adapter.scanBand(TunerBand::Dab);

    ASSERT_TRUE(list);
    EXPECT_EQ(list->completeness, api::ListCompleteness::Incomplete);
    EXPECT_EQ(rig.started().budget, radio_api::kFullDabLimits.budget);
}

// uses-cert: stamp GOLD 09CE-2730-4D38-9188
TEST(RadioScanAdapter, answersTheStationAFindStoppedOn)
{
    Rig rig;
    rig.publish({.kind = radio::ScanKind::Find}, kMatched);

    const auto found = rig.adapter.scanStation({});

    ASSERT_TRUE(found && found->fm);
    EXPECT_EQ(found->fm->frequency.value(), radio_api_test::kFmKhz);
    EXPECT_EQ(rig.started().limit.value(), radio::kScanDefaultFmSteps);
}

// uses-cert: stamp GOLD 45D1-3826-B08F-9AEE
TEST(RadioScanAdapter, rejectsANameNoStationCanHave)
{
    Rig rig;

    const auto refused = rig.adapter.scanStation({.name = "a\nb"});

    EXPECT_EQ(refused.error(), api::PortFailure::Rejected);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD BFA2-2296-B508-B879
TEST(RadioScanAdapter, answersTuneFailedForAScanThatFailed)
{
    Rig rig;
    rig.publish({}, {.state = radio::ScanState::Failed});

    EXPECT_EQ(rig.adapter.scanBand(TunerBand::Fm).error(),
              api::PortFailure::TuneFailed);
}

// uses-cert: stamp GOLD 9D17-679D-F5EE-E849
TEST(RadioScanAdapter, startsASweepAndAnswersBusy)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.start(TunerBand::Dab));
    rig.queue.answers.push_back(radio::CommandStatus{
        std::unexpected(radio::RadioError::Busy), {}});

    EXPECT_EQ(rig.adapter.start(TunerBand::Fm).error(),
              api::PortFailure::Busy);
    EXPECT_EQ(rig.started().kind, radio::ScanKind::Spectrum);
}

// uses-cert: stamp GOLD 2F0E-4AF8-6588-8375
TEST(RadioScanAdapter, readsTheSpectrumWithoutTheQueue)
{
    Rig rig;
    rig.box.begin({.kind = radio::ScanKind::Spectrum});
    rig.box.add(radio::SpectrumPoint{});

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, api::SpectrumState::Running);
    EXPECT_EQ(view->points.size(), 1U);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD C82E-FCB5-B663-4A80
TEST(RadioScanAdapter, showsNoSpectrumAfterAnotherOperation)
{
    Rig rig;
    rig.publish({}, {});

    EXPECT_EQ(rig.adapter.snapshot()->state, api::SpectrumState::Idle);
}

// uses-cert: stamp GOLD 162E-F8A7-FC0C-D441
TEST(ScanCall, StopsWaitingAtTheLimitAndCancels)
{
    Rig rig;
    rig.box.begin({});
    const core::Delay<core::ms> limit{radio_api_test::kScanWaitMs};

    const auto report = rig.scans.run({}, limit);

    ASSERT_FALSE(report);
    EXPECT_EQ(report.error(), api::PortFailure::Timeout);
    EXPECT_EQ(rig.time.nowMs(), radio_api_test::kScanWaitMs);
    ASSERT_EQ(rig.queue.commands.size(), 2U);
    EXPECT_TRUE(std::holds_alternative<radio::command::CancelScan>(
        rig.queue.commands.back()));
}

}  // namespace
