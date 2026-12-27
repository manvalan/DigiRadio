// uses-cert: stamp-file GOLD DDF7-9924-A7F0-BBD1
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
// uses-cert: stamp GOLD 3AA7-E954-7031-5F27
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_api::ScanCall scans{{queue, box, time, time}};
    radio_test::FakeAnalog analog;
    radio_api::RadioScanAdapter adapter{scans, analog};

    /// A band scan given the time of its route.
    // uses-cert: stamp GOLD 1DDD-23D7-6FE5-05B6
    std::expected<api::BandScanView, api::PortFailure> band(TunerBand which)
    {
        return adapter.scanBand(which, api::kBandScanDeadline);
    }

    /// A search given the time of its route.
    // uses-cert: stamp GOLD 234D-5726-7777-6A3D
    std::expected<api::ScanOutcome, api::PortFailure> search(
        const api::ScanRequest& request)
    {
        return adapter.scanStation(request, api::kStationScanDeadline);
    }

    /// The request of the last StartScan.
    // uses-cert: stamp GOLD 1ED4-0A5E-24D0-2620
    radio::ScanRequest started() const
    {
        return std::get<radio::command::StartScan>(queue.commands.front())
            .request;
    }

    /// Publishes an ended operation with one FM station.
    // uses-cert: stamp GOLD CB0F-63B2-9CAB-784D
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

// uses-cert: stamp GOLD B587-5AF8-E818-DF3B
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

// uses-cert: stamp GOLD 9D39-7562-4ED5-9CFF
TEST(RadioScanAdapter, saysWhenTheListIsPartial)
{
    Rig rig;
    rig.publish({}, {.completeness = radio::ScanCompleteness::Incomplete});

    const auto list = rig.band(TunerBand::Dab);

    ASSERT_TRUE(list);
    EXPECT_EQ(list->completeness, api::ScanCompleteness::Incomplete);
}

/// Choice 4c: the services of a list that never settled say it is partial.
// uses-cert: stamp GOLD D181-748E-FA6E-0956
TEST(RadioScanAdapter, marksTheServicesOfAPartialList)
{
    Rig rig;
    const radio::FoundDab whole{*radio::DabChannel::fromIndex(0)};
    radio::FoundDab partial = whole;
    partial.list = radio::ListWait::TimedOut;
    rig.box.begin({.band = radio::Band::Dab});
    rig.box.add(whole);
    rig.box.add(partial);
    rig.box.finish({});

    const auto list = rig.band(TunerBand::Dab);

    ASSERT_TRUE(list);
    ASSERT_EQ(list->dab.size(), 2U);
    EXPECT_EQ(list->dab.front().list, api::ScanCompleteness::Complete);
    EXPECT_EQ(list->dab.back().list, api::ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD 9595-B4E1-5683-D6E7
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

// uses-cert: stamp GOLD 8A42-2249-8DD9-B1CF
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

// uses-cert: stamp GOLD DEDE-E30C-49CA-9B98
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

// uses-cert: stamp GOLD 61BF-E75C-4135-1208
TEST(RadioScanAdapter, givesAFindInDabTheTimeOfItsRoute)
{
    Rig rig;
    rig.publish({.kind = radio::ScanKind::Find}, {});

    ASSERT_TRUE(rig.search({.band = TunerBand::Dab}));

    EXPECT_EQ(rig.started().budget,
              api::kStationScanDeadline - radio_api::kFindDabMargin);
}

// uses-cert: stamp GOLD E3B9-D2EF-6FB7-AFF7
TEST(RadioScanAdapter, answersTuneFailedForAScanThatFailed)
{
    Rig rig;
    rig.publish({}, {.state = radio::ScanState::Failed});

    EXPECT_EQ(rig.band(TunerBand::Fm).error(), api::PortFailure::TuneFailed);
}

// uses-cert: stamp GOLD 6E5A-EB2B-0F0A-AA54
TEST(RadioScanAdapter, answersNoSpectrumWithTheAnalogSideOff)
{
    Rig rig;
    rig.analog.on = false;

    EXPECT_EQ(rig.adapter.snapshot().error(), api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD 2F83-2F0B-A90C-74EF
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

// uses-cert: stamp GOLD C0FC-5E83-8FD2-D719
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

// uses-cert: stamp GOLD 4DB1-9005-C136-7229
TEST(RadioScanAdapter, showsNoSpectrumAfterAnotherOperation)
{
    Rig rig;
    rig.publish({}, {});

    EXPECT_EQ(rig.adapter.snapshot()->state, api::SpectrumState::Idle);
}

// uses-cert: stamp GOLD 91F7-606F-8FA5-607A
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
