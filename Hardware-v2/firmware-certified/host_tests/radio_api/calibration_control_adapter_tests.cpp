// uses-cert: stamp-file GOLD BCB3-DCE7-1A37-0079
/// @file
/// Host tests of the calibration port over a fake radio queue.

#include <gtest/gtest.h>

#include <optional>
#include <variant>

#include "../radio_core/fake_antenna_store.hpp"
#include "../radio_core/service_fakes.hpp"
#include "calibration_adapter_values.hpp"
#include "radio_api/calibration_control_adapter.hpp"

namespace {

using radio_api_test::kInBand;
using Failure = api::CalibrationFailure;

/// A queue that records the request and answers what the test set.
// uses-cert: stamp GOLD 4B4C-54AB-388C-6800
class ScriptedQueue final : public radio_api::IRadioCommandQueue {
public:
    std::optional<radio::CalibrationOutcome> answer;
    radio::RadioStatus outcome{};
    std::optional<radio_api::QueueFailure> failure;
    std::optional<radio::RadioCommand> got;
    std::uint64_t deadline = 0;

    [[nodiscard]] std::expected<radio::CommandStatus,
                                radio_api::QueueFailure>
    // uses-cert: stamp GOLD DD04-BCEA-90DA-0050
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
    // uses-cert: stamp GOLD 5047-74CB-56E1-073A
    void note(const radio::RadioCommand& command, core::Instant<core::ms> until)
    {
        got = command;
        deadline = static_cast<std::uint64_t>(until.fromOrigin().value());
    }
};

/// A clock that stands still.
// uses-cert: stamp GOLD 7A29-A197-1968-8AFA
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 0994-F2A9-4D6A-2600
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{
            core::Delay<core::ms>{radio_api_test::kNow}};
    }
};

/// The values of kProposed as a request writes them.
// uses-cert: stamp GOLD 5247-16FE-6620-DBD1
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
// uses-cert: stamp GOLD C080-1205-2686-C463
struct Rig {
    ScriptedQueue queue;
    StillClock clock;
    radio_test::FakeAnalog analog;
    radio_test::FakeAntennaStore antennas;
    radio_api::CalibrationControlAdapter adapter{queue, clock, analog,
                                                 antennas};

    /// A measure of one station in band.
    // uses-cert: stamp GOLD 774D-0F4A-F0C6-18D9
    [[nodiscard]] std::expected<api::CrystalProposalView, Failure> measure()
    {
        return adapter.measureCrystal(
            {kInBand, std::nullopt, api::ListeningPolicy::Keep},
            radio_api_test::kMeasureWithin);
    }

    /// Measures the proposal and leaves the report as the next answer.
    // uses-cert: stamp GOLD 4862-3A4A-976B-F31C
    void propose()
    {
        queue.answer = radio_api_test::kProposal;
        EXPECT_TRUE(measure().has_value());
        queue.answer = radio_api_test::kReport;
    }

    /// The change that confirms the proposal.
    // uses-cert: stamp GOLD 00A4-5CCE-9117-7E05
    [[nodiscard]] std::expected<api::CrystalAppliedView, Failure> apply()
    {
        return adapter.applyCrystal(accepted(), radio_api_test::kApplyWithin);
    }
};

}  // namespace

// uses-cert: stamp GOLD 7445-98AD-C844-CA66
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

// uses-cert: stamp GOLD 9A2B-E64A-A32E-08A9
TEST(CalibrationAdapter, MapsAReportWithinTheApplyBudget)
{
    Rig rig;
    rig.propose();
    const auto view = rig.apply();
    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->persisted, api::PersistOutcome::NotPersisted);
    EXPECT_EQ(rig.queue.deadline, radio_api_test::kApplyDeadline);
}

// uses-cert: stamp GOLD 8E3D-276D-2A5C-91D2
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

// uses-cert: stamp GOLD 1D0F-8306-E1A6-FD3E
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

// uses-cert: stamp GOLD 26D7-C84E-93B7-47C8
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

// uses-cert: stamp GOLD 76CA-21E0-F174-DE78
TEST(CalibrationAdapter, TellsWhenTheRadioDoesNotAnswer)
{
    Rig rig;
    rig.queue.failure = radio_api::QueueFailure::Timeout;
    EXPECT_EQ(rig.measure().error(), Failure::Timeout);
    rig.queue.failure = radio_api::QueueFailure::Full;
    EXPECT_EQ(rig.measure().error(), Failure::Unavailable);
}

// uses-cert: stamp GOLD EB22-28E6-7B6C-F1ED
TEST(CalibrationAdapter, TellsThatAScanHoldsTheRadio)
{
    Rig rig;
    rig.queue.outcome = std::unexpected(radio::RadioError::Busy);
    EXPECT_EQ(rig.measure().error(), Failure::Busy);
}

// uses-cert: stamp GOLD 5A30-83DF-B3B2-317F
TEST(CalibrationAdapter, AsksNothingToTheRadioWithTheAnalogSideOff)
{
    Rig rig;
    rig.propose();
    rig.queue.got.reset();
    rig.analog.on = false;
    EXPECT_EQ(rig.apply().error(), Failure::AnalogOff);
    EXPECT_FALSE(rig.queue.got.has_value());
}

// uses-cert: stamp GOLD 8EEB-9F50-F1CB-0499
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

// uses-cert: stamp GOLD 4421-19B2-3555-43B2
TEST(CalibrationAdapter, TellsThatTheCapacitorWasNotStored)
{
    Rig rig;
    rig.antennas.broken = true;
    const api::AntennaCalibration calibration{};
    EXPECT_EQ(rig.adapter.saveAntennaCap(calibration).error(),
              api::PortFailure::StoreFailed);
}
