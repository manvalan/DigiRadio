// uses-cert: stamp-file GOLD 83EE-F3A1-8668-B2EA
/// @file
/// Host tests of the scan ports over a fake queue and the real scan data.

#include <gtest/gtest.h>

#include "../radio_core/service_fakes.hpp"
#include "api/long_constants.hpp"
#include "fake_radio_command_queue.hpp"
#include "fake_radio_time.hpp"
#include "radio/scan_box.hpp"
#include "radio_api/radio_scan_adapter.hpp"
#include "radio_api/scan_limit_constants.hpp"
#include "radio_api_test_constants.hpp"

namespace {

using api::TunerBand;

/// The adapter over a queue that accepts and a box the test fills.
// uses-cert: stamp GOLD 6F12-66CF-7E1D-2A0C
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_api::ScanCall scans{{queue, box, time, time}};
    radio_test::FakeAnalog analog;
    radio_api::RadioScanAdapter adapter{scans, analog};

    /// A band scan given the time of its route.
    // uses-cert: stamp GOLD F1AD-21CD-0D3E-BC57
    std::expected<api::BandScanView, api::PortFailure> band(TunerBand which)
    {
        return adapter.scanBand(which, api::kBandScanDeadline);
    }

    /// A search given the time of its route.
    // uses-cert: stamp GOLD 02EB-5850-6363-31F9
    std::expected<api::ScanOutcome, api::PortFailure> search(
        const api::ScanRequest& request)
    {
        return adapter.scanStation(request, api::kStationScanDeadline);
    }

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

// uses-cert: stamp GOLD 1DBD-F319-8E37-2CB1
TEST(RadioScanAdapter, asksAFullFmScanWithItsBudget)
{
    Rig rig;
    rig.publish({}, {});

    const auto list = rig.band(TunerBand::Fm);

    ASSERT_TRUE(list);
    EXPECT_EQ(list->fm.size(), 1U);
    EXPECT_EQ(list->completeness, api::ScanCompleteness::Complete);
    EXPECT_EQ(rig.started().budget,
              api::kBandScanDeadline - radio_api::kFullScanMargin);
    EXPECT_EQ(rig.started().band, radio::Band::Fm);
}

// uses-cert: stamp GOLD BA3E-495E-35DB-3F17
TEST(RadioScanAdapter, saysWhenTheListIsPartial)
{
    Rig rig;
    rig.publish({}, {.completeness = radio::ScanCompleteness::Incomplete});

    const auto list = rig.band(TunerBand::Dab);

    ASSERT_TRUE(list);
    EXPECT_EQ(list->completeness, api::ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD 1B9E-A86A-8AAF-77C3
TEST(RadioScanAdapter, answersWhatItFoundWhenTheTimeIsOver)
{
    Rig rig;
    rig.box.begin({});
    const core::Frequency<core::kHz> khz{radio_api_test::kFmKhz};
    rig.box.add(radio::FoundFm{.frequency = *radio::FmFrequency::make(khz)});
    const core::Delay<core::ms> within{radio_api_test::kScanWaitMs};

    const auto list = rig.adapter.scanBand(TunerBand::Fm, within);

    ASSERT_TRUE(list);
    EXPECT_EQ(list->fm.size(), 1U);
    EXPECT_EQ(list->completeness, api::ScanCompleteness::Incomplete);
    EXPECT_TRUE(std::holds_alternative<radio::command::CancelScan>(
        rig.queue.commands.back()));
}

// uses-cert: stamp GOLD F2DA-3EFE-B5CA-0725
TEST(RadioScanAdapter, answersTheStationAFindStoppedOn)
{
    Rig rig;
    rig.publish({.kind = radio::ScanKind::Find}, kMatched);

    const auto found = rig.search({});

    ASSERT_TRUE(found && found->frequency);
    EXPECT_EQ(found->match, api::ScanMatch::Found);
    EXPECT_EQ(found->frequency->value(), radio_api_test::kFmKhz);
    EXPECT_EQ(rig.started().limit.value(), radio::kScanDefaultFmSteps);
}

// uses-cert: stamp GOLD B953-5FA8-6D37-DBBB
TEST(RadioScanAdapter, keepsAFindInFmWithinThePatienceOfTheApp)
{
    Rig rig;
    rig.publish({.kind = radio::ScanKind::Find}, {});

    const auto found = rig.search({});

    ASSERT_TRUE(found);
    EXPECT_EQ(found->match, api::ScanMatch::NotFound);
    EXPECT_EQ(rig.started().budget,
              radio_api::kFindFmRoute - radio_api::kFindFmMargin);
}

// uses-cert: stamp GOLD BD07-F71E-EB33-1FE2
TEST(RadioScanAdapter, givesAFindInDabTheTimeOfItsRoute)
{
    Rig rig;
    rig.publish({.kind = radio::ScanKind::Find}, {});

    ASSERT_TRUE(rig.search({.band = TunerBand::Dab}));

    EXPECT_EQ(rig.started().budget,
              api::kStationScanDeadline - radio_api::kFindDabMargin);
}

// uses-cert: stamp GOLD 75F4-4F54-0029-C612
TEST(RadioScanAdapter, answersTuneFailedForAScanThatFailed)
{
    Rig rig;
    rig.publish({}, {.state = radio::ScanState::Failed});

    EXPECT_EQ(rig.band(TunerBand::Fm).error(), api::PortFailure::TuneFailed);
}

// uses-cert: stamp GOLD E1F5-12B2-43EE-0799
TEST(RadioScanAdapter, answersNoSpectrumWithTheAnalogSideOff)
{
    Rig rig;
    rig.analog.on = false;

    EXPECT_EQ(rig.adapter.snapshot().error(), api::PortFailure::AnalogOff);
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
