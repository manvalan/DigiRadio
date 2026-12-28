// uses-cert: stamp-file GOLD BE13-C2A1-75D0-1F9C
/// @file
/// Host tests of the calibration port over a fake radio queue.

#include <gtest/gtest.h>

#include <optional>
#include <variant>

#include "../radio_core/fake_antenna_store.hpp"
#include "../radio_core/service_fakes.hpp"
#include "calibration_adapter_values.hpp"
#include "fake_crystal_job_proposal.hpp"
#include "radio/scan_box.hpp"
#include "radio_api/calibration_control_adapter.hpp"

namespace {

using radio_api_test::kInBand;
using Failure = api::CalibrationFailure;

/// A queue that records the request and answers what the test set.
// uses-cert: stamp GOLD 045E-D320-8305-E17A
class ScriptedQueue final : public radio_api::IRadioCommandQueue {
public:
    std::optional<radio::CalibrationOutcome> answer;
    radio::RadioStatus outcome{};
    std::optional<radio_api::QueueFailure> failure;
    std::optional<radio::RadioCommand> got;
    std::uint64_t deadline = 0;

    [[nodiscard]] std::expected<radio::CommandStatus,
                                radio_api::QueueFailure>
    // uses-cert: stamp GOLD 4190-3A0B-CC2E-9DF1
    submit(const radio::RadioCommand& command,
           core::Instant<core::ms> until) override
    {
        note(command, until);
        if (failure) {
            return std::unexpected(*failure);
        }
        return radio::CommandStatus{outcome, {}, answer};
    }

private:
    /// Keeps what was asked.
    // uses-cert: stamp GOLD 2AD3-E28E-FCC8-4EB1
    void note(const radio::RadioCommand& command, core::Instant<core::ms> until)
    {
        got = command;
        deadline = static_cast<std::uint64_t>(until.fromOrigin().value());
    }
};

/// A clock that stands still.
// uses-cert: stamp GOLD ACBC-0D68-D3D0-C16F
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD B58F-0D7F-516E-C8FC
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{
            core::Delay<core::ms>{radio_api_test::kNow}};
    }
};

/// The values of kProposed as a request writes them.
// uses-cert: stamp GOLD 3E18-8191-5589-E429
api::CrystalChange accepted()
{
    const core::Id<api::CrystalBiasTag> bias{radio_api_test::kBiasSetting};
    const core::Id<api::CrystalTrimTag> trim{radio_api_test::kTrimSetting};
    return {api::CrystalFrequencySetting::make(radio_api_test::kAccepted)
                .value(),
            api::CrystalBiasSetting::make(bias).value(),
            api::CrystalTrimSetting::make(trim).value()};
}

/// The adapter over the fakes.
// uses-cert: stamp GOLD 8CBB-7B01-5DF5-A3A4
struct Rig {
    ScriptedQueue queue;
    StillClock clock;
    radio_test::FakeAnalog analog;
    radio_test::FakeAntennaStore antennas;
    radio_api_test::FakeCrystalJobProposal job;
    radio::ScanBox scans{clock};
    radio_api::CalibrationControlAdapter adapter{
        {queue, clock, analog, antennas, job, scans}};

    /// A measure of one station in band.
    // uses-cert: stamp GOLD A7BB-74F6-5AB0-EE84
    [[nodiscard]] std::expected<api::CrystalProposalView, Failure> measure()
    {
        return adapter.measureCrystal(
            {kInBand, std::nullopt, api::ListeningPolicy::Keep},
            radio_api_test::kMeasureWithin);
    }

    /// Measures the proposal and leaves the report as the next answer.
    // uses-cert: stamp GOLD 734B-7BB9-3247-DDA6
    void propose()
    {
        queue.answer = radio_api_test::kProposal;
        EXPECT_TRUE(measure().has_value());
        queue.answer = radio_api_test::kReport;
    }

    /// The change that confirms the proposal.
    // uses-cert: stamp GOLD 6AF0-D5F4-2DEA-32E7
    [[nodiscard]] std::expected<api::CrystalAppliedView, Failure> apply()
    {
        return adapter.applyCrystal(accepted(), radio_api_test::kApplyWithin);
    }
};

}  // namespace

// uses-cert: stamp GOLD 4DDF-B99C-38D3-D77C
TEST(CalibrationAdapter, MapsAProposalWithinTheMeasureBudget)
{
    Rig rig;
    rig.queue.answer = radio_api_test::kProposal;
    const auto view = rig.measure();
    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->offset, radio_api_test::kMeasured);
    EXPECT_EQ(view->stations, api::StationCount::Two);
    EXPECT_EQ(view->restore, api::RestoreOutcome::Restored);
    EXPECT_EQ(view->change, api::ProposalChange::Changed);
    EXPECT_EQ(rig.queue.deadline, radio_api_test::kMeasureDeadline);
}

// uses-cert: stamp GOLD 011E-93EF-FC1E-5797
TEST(CalibrationAdapter, MapsAReportWithinTheApplyBudget)
{
    Rig rig;
    rig.propose();
    const auto view = rig.apply();
    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->persisted, api::PersistOutcome::NotPersisted);
    EXPECT_EQ(rig.queue.deadline, radio_api_test::kApplyDeadline);
}

// uses-cert: stamp GOLD 113A-0E2C-6243-6C0E
TEST(CalibrationAdapter, SendsTheValuesOfTheChange)
{
    Rig rig;
    rig.propose();
    ASSERT_TRUE(rig.apply().has_value());
    const auto& sent = std::get<radio::command::ApplyCrystal>(
        std::get<radio::command::Calibration>(*rig.queue.got));
    EXPECT_EQ(sent.bias->value(), radio_api_test::kBiasSetting);
    EXPECT_EQ(sent.crystal->value(), radio_api_test::kAccepted);
}

// uses-cert: stamp GOLD BB03-71ED-C412-F1A9
TEST(CalibrationAdapter, RefusesAStationOutsideTheBandWithoutAsking)
{
    Rig rig;
    const auto far = rig.adapter.measureCrystal(
        {kInBand, radio_api_test::kOutOfBand, api::ListeningPolicy::Keep},
        radio_api_test::kMeasureWithin);
    ASSERT_FALSE(far.has_value());
    EXPECT_EQ(far.error(), Failure::Rejected);
    EXPECT_FALSE(rig.queue.got.has_value());
}

// uses-cert: stamp GOLD ECAF-E94E-D920-75E6
TEST(CalibrationAdapter, TellsTheErrorOfTheRadio)
{
    Rig rig;
    rig.queue.answer =
        std::unexpected(radio::XtalError::StationsDisagree);
    EXPECT_EQ(rig.measure().error(), Failure::StationsDisagree);
    rig.propose();
    rig.queue.answer = std::unexpected(radio::XtalError::AnalogOff);
    EXPECT_EQ(rig.apply().error(), Failure::AnalogOff);
}

// uses-cert: stamp GOLD C663-3710-6CA2-04E5
TEST(CalibrationAdapter, TellsWhenTheRadioDoesNotAnswer)
{
    Rig rig;
    rig.queue.failure = radio_api::QueueFailure::Timeout;
    EXPECT_EQ(rig.measure().error(), Failure::Timeout);
    rig.queue.failure = radio_api::QueueFailure::Full;
    EXPECT_EQ(rig.measure().error(), Failure::Unavailable);
}

// uses-cert: stamp GOLD 9ACA-D18B-49CA-DA92
TEST(CalibrationAdapter, TellsThatAScanHoldsTheRadio)
{
    Rig rig;
    rig.queue.outcome = std::unexpected(radio::RadioError::Busy);
    EXPECT_EQ(rig.measure().error(), Failure::Busy);
}

/// A job under way holds the radio (Architetto, 28/12 05:45): Busy, and
/// neither the proposal nor the radio task is asked.
// uses-cert: stamp GOLD 2CA4-B2C7-389B-A152
TEST(CalibrationAdapter, AJobUnderWayIsBusyAndAsksNothing)
{
    Rig rig;
    rig.propose();
    rig.job.confirmed = true;
    rig.scans.begin({.kind = radio::ScanKind::Crystal});
    rig.queue.got.reset();

    EXPECT_EQ(rig.apply().error(), Failure::Busy);
    EXPECT_FALSE(rig.queue.got.has_value());
    EXPECT_EQ(rig.job.checks(), 0U);
}

// uses-cert: stamp GOLD F870-5943-3548-1D50
TEST(CalibrationAdapter, AsksNothingToTheRadioWithTheAnalogSideOff)
{
    Rig rig;
    rig.propose();
    rig.queue.got.reset();
    rig.analog.on = false;
    EXPECT_EQ(rig.apply().error(), Failure::AnalogOff);
    EXPECT_FALSE(rig.queue.got.has_value());
}

// uses-cert: stamp GOLD 5E48-F91F-BE3B-7319
TEST(CalibrationAdapter, KeepsTheAntennaCapacitorOfABand)
{
    Rig rig;
    ASSERT_TRUE(rig.adapter.saveAntennaCap(
        {api::TunerBand::Dab,
         api::AntennaCap::fixed(api::AntennaCapRange::kMax)}));
    EXPECT_EQ(rig.antennas.load(radio::Band::Dab)->chipValue(),
              api::AntennaCapRange::kMax.value());
    EXPECT_FALSE(rig.antennas.load(radio::Band::Fm));
}

// uses-cert: stamp GOLD 795C-58FE-F39D-38BD
TEST(CalibrationAdapter, TellsThatTheCapacitorWasNotStored)
{
    Rig rig;
    rig.antennas.broken = true;
    const api::AntennaCalibration calibration{};
    EXPECT_EQ(rig.adapter.saveAntennaCap(calibration).error(),
              api::PortFailure::StoreFailed);
}

/// Condition 3 of the plan: the values of a complete crystal job of this
/// boot are applied without a measure.
// uses-cert: stamp GOLD 3860-98AA-1C8A-33F5
TEST(CalibrationAdapter, AppliesTheValuesOfACompleteCrystalJob)
{
    Rig rig;
    rig.job.confirmed = true;
    rig.queue.answer = radio_api_test::kReport;

    ASSERT_TRUE(rig.apply().has_value());

    ASSERT_TRUE(rig.queue.got.has_value());
    EXPECT_TRUE(std::holds_alternative<radio::command::ApplyCrystal>(
        std::get<radio::command::Calibration>(*rig.queue.got)));
}

/// Without a measure and without a job nothing reaches the radio.
// uses-cert: stamp GOLD 4D30-1A0B-9CA6-D1BE
TEST(CalibrationAdapter, WithoutMeasureOrJobNothingIsApplied)
{
    Rig rig;

    EXPECT_EQ(rig.apply().error(), Failure::NotMeasured);

    EXPECT_EQ(rig.job.checks(), 1U);
    EXPECT_FALSE(rig.queue.got.has_value());
}
