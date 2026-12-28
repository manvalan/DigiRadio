// uses-cert: stamp-file GOLD 20F9-0026-2414-22D5
/// @file
/// The crystal job port and its check over a fake queue and the real data.

#include <gtest/gtest.h>

#include <variant>

#include "crystal_job_rigs.hpp"
#include "radio_api/scan_limit_constants.hpp"

namespace {

using api::CrystalJobState;
using api::JobFailure;
using radio_api_test::CrystalJobRig;

/// A request on two stations that keeps the CTUN in use.
// uses-cert: stamp GOLD 4E8D-44FB-C849-804D
api::CrystalJobRequest twoStations()
{
    return {.station = core::Frequency<core::kHz>{
                radio_api_test::kJobFirstKhz},
            .second = core::Frequency<core::kHz>{
                radio_api_test::kJobSecondKhz},
            .trim = api::TrimPolicy::Keep};
}

/// The answer of the radio task to a factory.
// uses-cert: stamp GOLD 0638-5736-3ED0-95AA
radio::CommandStatus forgotten(const radio::CalibrationOutcome& outcome)
{
    return {{}, {}, outcome};
}

constexpr radio::ScanOutcome kComplete{};
constexpr radio::ScanOutcome kPartial{
    .completeness = radio::ScanCompleteness::Incomplete};

}  // namespace

// uses-cert: stamp GOLD EAB1-8917-B165-C6C0
TEST(CrystalJobAdapter, StartsAnFmJobWithTheStationsAndTheBudget)
{
    CrystalJobRig rig;

    ASSERT_TRUE(rig.adapter.start(twoStations()));

    ASSERT_EQ(rig.radio.queue.commands.size(), 1U);
    const radio::ScanRequest request =
        std::get<radio::command::StartScan>(rig.radio.queue.commands.front())
            .request;
    EXPECT_EQ(request.kind, radio::ScanKind::Crystal);
    EXPECT_EQ(request.band, radio::Band::Fm);
    EXPECT_EQ(request.budget, radio_api::kCrystalJobLimits.budget);
    ASSERT_TRUE(request.targets.crystal.has_value());
    const radio::CrystalJobRequest& asked = *request.targets.crystal;
    EXPECT_EQ(asked.first.frequency().value(), radio_api_test::kJobFirstKhz);
    ASSERT_TRUE(asked.second.has_value());
    EXPECT_EQ(asked.second->frequency().value(),
              radio_api_test::kJobSecondKhz);
    EXPECT_EQ(asked.trim, radio::TrimChoice::Keep);
}

// uses-cert: stamp GOLD B0DF-C32F-8355-7C7F
TEST(CrystalJobAdapter, WithoutPolicyTheJobSearchesOnOneStation)
{
    CrystalJobRig rig;

    ASSERT_TRUE(rig.adapter.start({.station = core::Frequency<core::kHz>{
                                       radio_api_test::kJobFirstKhz}}));

    const auto& asked =
        *std::get<radio::command::StartScan>(rig.radio.queue.commands.front())
             .request.targets.crystal;
    EXPECT_FALSE(asked.second.has_value());
    EXPECT_EQ(asked.trim, radio::TrimChoice::Search);
}

// uses-cert: stamp GOLD 1181-4BB3-077E-1822
TEST(CrystalJobAdapter, AStationOffTheBandOrTheAnalogOffStartsNothing)
{
    CrystalJobRig rig;
    api::CrystalJobRequest outside = twoStations();
    outside.second =
        core::Frequency<core::kHz>{radio_api_test::kOutsideFmKhz};

    // A value off the band, not a body it cannot read (Verifica 1, 368).
    EXPECT_EQ(rig.adapter.start(outside).error(), JobFailure::InvalidValue);
    rig.radio.analog.on = false;
    EXPECT_EQ(rig.adapter.start(twoStations()).error(),
              JobFailure::AnalogOff);
    EXPECT_TRUE(rig.radio.queue.commands.empty());
}

// uses-cert: stamp GOLD C506-D4E1-0A11-2B4D
TEST(CrystalJobAdapter, ARadioWithAnotherJobIsBusy)
{
    CrystalJobRig rig;
    rig.radio.queue.answers.push_back(radio::CommandStatus{
        std::unexpected(radio::RadioError::Busy), {}});

    EXPECT_EQ(rig.adapter.start(twoStations()).error(), JobFailure::Busy);
}

/// Condition 4 of the plan: a read never waits for the radio task.
// uses-cert: stamp GOLD 2850-EA8F-86F5-3A59
TEST(CrystalJobAdapter, AReadTellsAnotherJobAsIdleWithTheValuesInUse)
{
    CrystalJobRig rig;
    rig.radio.box.begin({.kind = radio::ScanKind::Spectrum});

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CrystalJobState::Idle);
    EXPECT_TRUE(view->points.empty());
    EXPECT_EQ(view->inUse.origin, api::CrystalOriginView::Eeprom);
    EXPECT_EQ(view->inUse.values.trim.value().value(),
              radio_test::kBootCtun);
    EXPECT_TRUE(rig.radio.queue.commands.empty());
}

// uses-cert: stamp GOLD 689F-4987-B86B-BDCB
TEST(CrystalJobAdapter, AJobUnderWayShowsItsTrials)
{
    CrystalJobRig rig;
    rig.tried();
    rig.radio.box.progress(
        core::Ratio<core::percent>{radio_api_test::kHalfWay});

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CrystalJobState::Running);
    EXPECT_EQ(view->progress.value(), radio_api_test::kHalfWay);
    ASSERT_EQ(view->points.size(), 2U);
    EXPECT_EQ(view->points[1].ctun, radio_api_test::kSecondTrial);
    EXPECT_EQ(view->points[1].offset.value(),
              radio_api_test::kSecondTrialPpm);
    EXPECT_FALSE(view->proposal.has_value());
    EXPECT_FALSE(view->error.has_value());
}

// uses-cert: stamp GOLD 0244-21BF-04DC-F54B
TEST(CrystalJobAdapter, ACompleteJobShowsItsProposal)
{
    CrystalJobRig rig;
    rig.proposed(kComplete);

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CrystalJobState::Done);
    ASSERT_TRUE(view->proposal.has_value());
    EXPECT_EQ(view->proposal->proposed.trim.value().value(),
              radio_api_test::kProposedCtun);
    EXPECT_EQ(view->proposal->offset.value(), radio_api_test::kMeasuredPpm);
    EXPECT_EQ(view->proposal->stations, api::StationCount::Two);
    EXPECT_FALSE(view->error.has_value());
}

// uses-cert: stamp GOLD DFB4-25E5-16B4-0021
TEST(CrystalJobAdapter, AJobOutOfTimeIsIncomplete)
{
    CrystalJobRig rig;
    rig.tried();
    rig.radio.box.finish(kPartial);

    const auto view = rig.adapter.snapshot();

    ASSERT_TRUE(view);
    EXPECT_EQ(view->state, CrystalJobState::Done);
    EXPECT_FALSE(view->proposal.has_value());
    EXPECT_EQ(view->error, api::CrystalJobError::Incomplete);
}

// uses-cert: stamp GOLD D780-DE8F-82E9-031D
TEST(CrystalJobAdapter, AStoppedJobSaysWhy)
{
    CrystalJobRig failed;
    failed.failed(radio::XtalError::OutOfLimits);
    CrystalJobRig cancelled;
    cancelled.failed(radio::XtalError::Cancelled);
    // An update or the standby drops the job without asking it.
    CrystalJobRig dropped;
    dropped.tried();
    dropped.radio.box.finish({.state = radio::ScanState::Failed});

    EXPECT_EQ(failed.adapter.snapshot()->state, CrystalJobState::Failed);
    EXPECT_EQ(failed.adapter.snapshot()->error,
              api::CrystalJobError::OutOfLimits);
    for (CrystalJobRig* rig : {&cancelled, &dropped}) {
        const auto view = rig->adapter.snapshot();
        EXPECT_EQ(view->state, CrystalJobState::Cancelled);
        EXPECT_EQ(view->error, api::CrystalJobError::Cancelled);
        EXPECT_EQ(view->points.size(), 2U);
    }
}

// uses-cert: stamp GOLD 7C6F-ED53-44C3-A19C
TEST(CrystalJobAdapter, OnlyACrystalJobUnderWayIsCancelled)
{
    CrystalJobRig rig;
    rig.radio.box.begin({.kind = radio::ScanKind::AntennaCurve});
    ASSERT_TRUE(rig.adapter.cancel());
    EXPECT_TRUE(rig.radio.queue.commands.empty());

    rig.radio.box.begin(radio_api_test::crystalRequest());
    ASSERT_TRUE(rig.adapter.cancel());

    ASSERT_EQ(rig.radio.queue.commands.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<radio::command::CancelScan>(
        rig.radio.queue.commands.front()));
}

// uses-cert: stamp GOLD F9E0-0CB9-35D5-DB96
TEST(CrystalJobAdapter, TheFactoryGoesThroughTheRadioTask)
{
    CrystalJobRig rig;
    rig.radio.queue.answers.push_back(forgotten(radio_test::kBootResolved));

    const auto inUse = rig.adapter.factory();

    ASSERT_TRUE(inUse);
    EXPECT_EQ(inUse->origin, api::CrystalOriginView::Factory);
    ASSERT_EQ(rig.radio.queue.commands.size(), 1U);
    const auto* calibration =
        std::get_if<radio::command::Calibration>(&rig.radio.queue.commands[0]);
    ASSERT_NE(calibration, nullptr);
    EXPECT_TRUE(
        std::holds_alternative<radio::command::ForgetCrystal>(*calibration));
}

// uses-cert: stamp GOLD B355-92FE-B944-9E44
TEST(CrystalJobAdapter, TheRefusalsOfTheFactoryHaveTheirFailures)
{
    CrystalJobRig rig;
    rig.radio.queue.answers.push_back(
        forgotten(std::unexpected(radio::XtalError::Listening)));
    rig.radio.queue.answers.push_back(
        forgotten(std::unexpected(radio::XtalError::SaveFailed)));
    rig.radio.queue.answers.push_back(
        std::unexpected(radio_api::QueueFailure::Timeout));
    rig.radio.queue.answers.push_back(
        forgotten(std::unexpected(radio::XtalError::AnalogOff)));

    EXPECT_EQ(rig.adapter.factory().error(), JobFailure::Busy);
    EXPECT_EQ(rig.adapter.factory().error(), JobFailure::StoreFailed);
    EXPECT_EQ(rig.adapter.factory().error(), JobFailure::Timeout);
    // Verifica 1 on PR 368: with the audio off it says so, not "rejected".
    EXPECT_EQ(rig.adapter.factory().error(), JobFailure::AnalogOff);
}

// uses-cert: stamp GOLD 0731-6F94-BD2E-1D99
TEST(CrystalJobProposal, ConfirmsTheValuesOfACompleteJob)
{
    CrystalJobRig rig;
    rig.proposed(kComplete);

    EXPECT_TRUE(rig.check.confirms(
        CrystalJobRig::applyOf(radio_api_test::kProposed)));
    EXPECT_FALSE(rig.check.confirms(
        CrystalJobRig::applyOf(radio_test::kBootParams)));
    radio::command::ApplyCrystal partly =
        CrystalJobRig::applyOf(radio_api_test::kProposed);
    partly.trim.reset();
    EXPECT_FALSE(rig.check.confirms(partly));
}

/// Condition 3 of the plan: only a complete proposal of this boot.
// uses-cert: stamp GOLD 6BCE-3A67-B91E-6089
TEST(CrystalJobProposal, NeverConfirmsAnIncompleteOrStaleProposal)
{
    const auto asked = CrystalJobRig::applyOf(radio_api_test::kProposed);
    CrystalJobRig partial;
    partial.proposed(kPartial);
    CrystalJobRig running;
    running.tried();
    running.findings.propose(radio_api_test::jobProposal());
    CrystalJobRig applied;
    applied.proposed(kComplete);
    applied.settings.adopt(radio_api_test::kProposed);
    CrystalJobRig other;
    other.proposed(kComplete);
    other.radio.box.begin({.kind = radio::ScanKind::Spectrum});

    EXPECT_FALSE(partial.check.confirms(asked));
    EXPECT_FALSE(running.check.confirms(asked));
    EXPECT_FALSE(applied.check.confirms(asked));
    EXPECT_FALSE(other.check.confirms(asked));
}
