// uses-cert: stamp-file GOLD 7291-BB64-7654-4871
/// @file
/// The curve port over a fake queue, the real scan data and a fake record.

#include <gtest/gtest.h>

#include <span>
#include <vector>

#include "../radio_core/service_fakes.hpp"
#include "curve_adapter_test_constants.hpp"
#include "curve_test_constants.hpp"
#include "fake_radio_command_queue.hpp"
#include "fake_radio_time.hpp"
#include "fake_varactor_store.hpp"
#include "radio/scan_box.hpp"
#include "radio_api/antenna_curve_adapter.hpp"
#include "radio_api/scan_limit_constants.hpp"

namespace {

using api::CurveJobState;
using api::JobFailure;
using radio::ScanKind;

/// The request of a curve, as the box is told it began.
// uses-cert: stamp GOLD A009-36AE-7A84-DEF6
radio::ScanRequest curveRequest()
{
    return {.kind = ScanKind::AntennaCurve, .band = radio::Band::Dab};
}

/// The adapter over a queue that accepts, a box and a record the test
/// fills.
// uses-cert: stamp GOLD 4DE0-1CEE-5449-1E7B
struct Rig {
    radio_api_test::FakeRadioCommandQueue queue;
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_api::ScanCall scans{{queue, box, time, time}};
    radio_test::FakeAnalog analog;
    radio_test::FakeVaractorStore store;
    radio_api::AntennaCurveAdapter adapter{{scans, analog, store}};

    /// The request of the last StartScan.
    // uses-cert: stamp GOLD 15E5-5CF6-29D8-45B1
    [[nodiscard]] radio::ScanRequest started() const
    {
        return std::get<radio::command::StartScan>(queue.commands.back())
            .request;
    }

    /// Publishes the points of a curve on a channel.
    template <std::size_t Count>
    // uses-cert: stamp GOLD 061F-A058-2FFD-D685
    void measure(std::string_view name,
                 const std::array<radio_test::CurveStep, Count>& steps)
    {
        const radio::DabChannel channel = *radio::dabChannelNamed(name);
        for (const radio_test::CurveStep& step : steps) {
            box.add(radio::SpectrumPoint{
                .channel = channel,
                .curve = radio::CurveReading{
                    *radio::AntennaCapacitor::make(step.capacitor),
                    radio::FineRssi{step.q8}}});
        }
    }

    /// A curve of two peaks, ended as the outcome says.
    // uses-cert: stamp GOLD 5EA5-1241-852E-BB32
    void endedCurve(const radio::ScanOutcome& outcome)
    {
        box.begin(curveRequest());
        measure("6D", radio_test::kPeakCurve);
        measure("12A", radio_test::kHighPeakCurve);
        box.finish(outcome);
    }
};

/// The channels of the names.
// uses-cert: stamp GOLD 6411-4788-58C6-988B
radio::DabChannelSet setOf(std::initializer_list<std::string_view> names)
{
    radio::DabChannelSet set;
    for (const std::string_view name : names) {
        set.add(*radio::dabChannelNamed(name));
    }
    return set;
}

/// A failure that noted a refused command.
constexpr radio::ScanOutcome kRadioFailure{
    .state = radio::ScanState::Failed,
    .tally = {.skipped = 1, .fault = radio::ScanFault{}}};

}  // namespace

// uses-cert: stamp GOLD FE79-35E5-2BF1-5391
TEST(AntennaCurveAdapter, StartsTheDefaultChannelsWithTheBudgetOfACurve)
{
    Rig rig;

    ASSERT_TRUE(rig.adapter.start({}));

    const radio::ScanRequest request = rig.started();
    EXPECT_EQ(request.kind, ScanKind::AntennaCurve);
    EXPECT_EQ(request.band, radio::Band::Dab);
    EXPECT_EQ(request.budget, radio_api::kCurveLimits.budget);
    EXPECT_EQ(request.targets.channels, setOf({"6D", "10C", "10D", "12A"}));
}

// uses-cert: stamp GOLD CC33-13D2-CE5D-5720
TEST(AntennaCurveAdapter, StartsTheChannelsNamed)
{
    Rig rig;

    ASSERT_TRUE(rig.adapter.start({{"12A", "5A"}}));

    EXPECT_EQ(rig.started().targets.channels, setOf({"5A", "12A"}));
}

// uses-cert: stamp GOLD 505D-1414-1235-7193
TEST(AntennaCurveAdapter, AnUnknownChannelOrTheAnalogOffStartsNothing)
{
    Rig rig;

    EXPECT_EQ(rig.adapter.start({{"6D", "14A"}}).error(),
              JobFailure::UnknownChannel);
    rig.analog.on = false;
    EXPECT_EQ(rig.adapter.start({}).error(), JobFailure::AnalogOff);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD 6CF2-2253-3941-A33F
TEST(AntennaCurveAdapter, ARadioWithAnotherJobIsBusy)
{
    Rig rig;
    rig.queue.answers.push_back(radio::CommandStatus{
        std::unexpected(radio::RadioError::Busy), {}});

    EXPECT_EQ(rig.adapter.start({}).error(), JobFailure::Busy);
}

/// Condition 4 of the plan: a read never waits for the radio task.
// uses-cert: stamp GOLD 873E-E8A1-17C9-5551
TEST(AntennaCurveAdapter, AReadTellsAnotherJobAsIdleAndAsksNothing)
{
    Rig rig;
    rig.box.begin({.kind = ScanKind::Spectrum});

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CurveJobState::Idle);
    EXPECT_TRUE(view->points.empty());
    EXPECT_EQ(view->inUse.codes.varm, radio_api_test::kFactorySlope);
    EXPECT_EQ(view->inUse.codes.varb, radio_api_test::kFactoryIntercept);
    EXPECT_EQ(view->inUse.origin, api::VaractorOriginView::Factory);
    EXPECT_TRUE(rig.queue.commands.empty());
}

// uses-cert: stamp GOLD ECE5-8FBC-9703-6E5F
TEST(AntennaCurveAdapter, ACurveUnderWayShowsItsPoints)
{
    Rig rig;
    rig.box.begin(curveRequest());
    rig.box.progress(core::Ratio<core::percent>{radio_api_test::kRunningShare});
    rig.measure("6D", std::to_array<radio_test::CurveStep>(
                          {{radio_api_test::kRunningCap,
                            radio_api_test::kRunningQ8}}));

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CurveJobState::Running);
    EXPECT_EQ(view->progress.value(), radio_api_test::kRunningShare);
    ASSERT_EQ(view->points.size(), 1U);
    EXPECT_EQ(view->points[0].channel, "6D");
    EXPECT_EQ(view->points[0].antcap, radio_api_test::kRunningCap);
    EXPECT_DOUBLE_EQ(view->points[0].rssi, radio_api_test::kRunningDbuv);
    EXPECT_FALSE(view->proposal);
    EXPECT_FALSE(view->error);
}

// uses-cert: stamp GOLD 0630-B54F-F78C-79A7
TEST(AntennaCurveAdapter, ACompleteCurveProposesItsLine)
{
    Rig rig;
    rig.endedCurve({});

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CurveJobState::Done);
    ASSERT_TRUE(view->proposal);
    EXPECT_EQ(view->proposal->codes.varm, radio_api_test::kPeaksSlope);
    EXPECT_EQ(view->proposal->codes.varb, radio_api_test::kPeaksIntercept);
    ASSERT_EQ(view->proposal->best.size(), radio_test::kWideBestCount);
    EXPECT_EQ(view->proposal->best[0].channel, "6D");
    EXPECT_EQ(view->proposal->best[0].antcap, radio_test::kPeakCapacitor);
    EXPECT_EQ(view->proposal->kind, api::CurveKindView::Line);
    EXPECT_FALSE(view->error);
}

/// Q11i: 10C, 10D and 12A (Massa) are too close for a slope; their offset
/// is proposed and applied as a line with VARM 0.
// uses-cert: stamp GOLD 011A-E801-474C-A75B
TEST(AntennaCurveAdapter, NearChannelsProposeAndApplyAnOffset)
{
    Rig rig;
    rig.box.begin(curveRequest());
    rig.measure("10C", radio_test::kFlatTopCurve);
    rig.measure("10D", radio_test::kFlatTopCurve);
    rig.measure("12A", radio_test::kFlatTopCurve);
    rig.box.finish({});

    const auto view = rig.adapter.snapshot();
    const auto inUse = rig.adapter.apply();

    ASSERT_TRUE(view && view->proposal);
    EXPECT_EQ(view->proposal->kind, api::CurveKindView::Offset);
    EXPECT_EQ(view->proposal->codes.varm, 0);
    EXPECT_EQ(view->proposal->codes.varb, radio_test::kFlatTopIntercept);
    ASSERT_TRUE(inUse && rig.store.saved);
    EXPECT_EQ(inUse->origin, api::VaractorOriginView::Nvs);
    EXPECT_EQ(rig.store.saved->codes(),
              (radio::VaractorCodes{0, radio_test::kFlatTopIntercept}));
}

// uses-cert: stamp GOLD 8335-5386-04FE-3E29
TEST(AntennaCurveAdapter, AStoppedCurveSaysWhy)
{
    Rig rig;
    rig.endedCurve({.state = radio::ScanState::Failed});
    const auto cancelled = rig.adapter.snapshot();
    rig.endedCurve(kRadioFailure);
    const auto failed = rig.adapter.snapshot();
    rig.endedCurve({.completeness = radio::ScanCompleteness::Incomplete});
    const auto partial = rig.adapter.snapshot();

    EXPECT_EQ(cancelled->state, CurveJobState::Cancelled);
    EXPECT_EQ(cancelled->error, api::CurveError::Cancelled);
    EXPECT_EQ(failed->state, CurveJobState::Failed);
    EXPECT_EQ(failed->error, api::CurveError::Radio);
    EXPECT_EQ(partial->state, CurveJobState::Done);
    EXPECT_EQ(partial->error, api::CurveError::Incomplete);
    EXPECT_FALSE(partial->proposal);
}

/// Condition 3 of the plan: only a complete proposal of this boot.
// uses-cert: stamp GOLD E82C-9A0A-2093-32A3
TEST(AntennaCurveAdapter, ApplySavesTheLineOfACompleteCurve)
{
    Rig rig;
    rig.endedCurve({});

    const auto inUse = rig.adapter.apply();

    ASSERT_TRUE(inUse);
    EXPECT_EQ(inUse->origin, api::VaractorOriginView::Nvs);
    EXPECT_EQ(inUse->codes.varm, radio_api_test::kPeaksSlope);
    ASSERT_TRUE(rig.store.saved);
    EXPECT_EQ(rig.store.saved->codes(),
              (radio::VaractorCodes{radio_api_test::kPeaksSlope,
                                    radio_api_test::kPeaksIntercept}));
}

// uses-cert: stamp GOLD 218B-C004-B709-A831
TEST(AntennaCurveAdapter, ApplyTakesNothingButACompleteCurve)
{
    Rig rig;
    const auto nothing = rig.adapter.apply();
    rig.endedCurve({.completeness = radio::ScanCompleteness::Incomplete});
    const auto partial = rig.adapter.apply();
    rig.endedCurve({.state = radio::ScanState::Failed});
    const auto cancelled = rig.adapter.apply();
    rig.box.begin(curveRequest());
    const auto running = rig.adapter.apply();

    for (const auto& refused : {nothing, partial, cancelled, running}) {
        EXPECT_EQ(refused.error(), JobFailure::NotMeasured);
    }
    EXPECT_FALSE(rig.store.saved);
}

/// A channel the job dropped gives no best, points or not: the line comes
/// from the others (Architetto, 28/12 02:55).
// uses-cert: stamp GOLD DE9F-2411-3FA4-B50F
TEST(AntennaCurveAdapter, ADroppedChannelLeavesTheLineOfTheOthers)
{
    Rig rig;
    rig.box.begin(curveRequest());
    rig.measure("6D", radio_test::kPeakCurve);
    rig.measure("10C", radio_test::kFlatTopCurve);
    rig.measure("12A", radio_test::kHighPeakCurve);
    radio::ScanOutcome outcome{};
    outcome.tally.dropped = setOf({"10C"});
    rig.box.finish(outcome);

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    ASSERT_TRUE(view->proposal);
    EXPECT_EQ(view->proposal->codes.varm, radio_api_test::kPeaksSlope);
    EXPECT_EQ(view->proposal->codes.varb, radio_api_test::kPeaksIntercept);
    EXPECT_EQ(view->proposal->best.size(), radio_test::kWideBestCount);
    EXPECT_TRUE(rig.adapter.apply());
}

/// A drop that leaves one channel leaves no line, and nothing to apply.
// uses-cert: stamp GOLD E0A5-FEA3-088C-D502
TEST(AntennaCurveAdapter, ADropThatLeavesOneChannelGivesNoLine)
{
    Rig rig;
    radio::ScanOutcome outcome{};
    outcome.tally.dropped = setOf({"12A"});
    rig.endedCurve(outcome);

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_FALSE(view->proposal);
    EXPECT_EQ(view->error, api::CurveError::TooFewChannels);
    EXPECT_EQ(rig.adapter.apply().error(), JobFailure::NotMeasured);
    EXPECT_FALSE(rig.store.saved);
}

// uses-cert: stamp GOLD C685-4562-A001-DC69
TEST(AntennaCurveAdapter, ABrokenRecordIsAStoreFailure)
{
    Rig rig;
    rig.endedCurve({});
    rig.store.broken = true;

    EXPECT_EQ(rig.adapter.apply().error(), JobFailure::StoreFailed);
    EXPECT_EQ(rig.adapter.factory().error(), JobFailure::StoreFailed);
}

// uses-cert: stamp GOLD 50F5-16BC-1863-247D
TEST(AntennaCurveAdapter, FactoryPutsTheConstantsBackInUse)
{
    Rig rig;
    rig.endedCurve({});
    ASSERT_TRUE(rig.adapter.apply());

    const auto inUse = rig.adapter.factory();

    ASSERT_TRUE(inUse);
    EXPECT_EQ(inUse->origin, api::VaractorOriginView::Factory);
    EXPECT_EQ(inUse->codes.varm, radio_api_test::kFactorySlope);
}

// uses-cert: stamp GOLD 3FBA-FF02-35CC-02DE
TEST(AntennaCurveAdapter, OnlyACurveUnderWayIsCancelled)
{
    Rig rig;
    rig.box.begin({.kind = ScanKind::Spectrum});
    ASSERT_TRUE(rig.adapter.cancel());
    EXPECT_TRUE(rig.queue.commands.empty());

    rig.box.begin(curveRequest());
    ASSERT_TRUE(rig.adapter.cancel());

    ASSERT_EQ(rig.queue.commands.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<radio::command::CancelScan>(
        rig.queue.commands.front()));
}
