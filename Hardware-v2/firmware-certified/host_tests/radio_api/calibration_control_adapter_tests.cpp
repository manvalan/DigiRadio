// uses-cert: stamp-file GOLD 1F1C-1E7A-9188-51D9
/// @file
/// Host tests of the calibration port over a fake radio queue.

#include <gtest/gtest.h>

#include <optional>
#include <variant>

#include "../radio_core/service_fakes.hpp"
#include "calibration_adapter_values.hpp"
#include "radio_api/calibration_control_adapter.hpp"

namespace {

using radio_api_test::kInBand;
using Failure = api::CalibrationFailure;

/// A queue that records the request and answers what the test set.
// uses-cert: stamp GOLD EE50-0F4D-25D1-A776
class ScriptedQueue final : public radio_api::IRadioCommandQueue {
public:
    std::optional<radio::CalibrationOutcome> answer;
    std::optional<radio_api::QueueFailure> failure;
    std::optional<radio::RadioCommand> got;
    std::uint64_t deadline = 0;

    [[nodiscard]] std::expected<radio::CommandStatus,
                                radio_api::QueueFailure>
    // uses-cert: stamp GOLD 509B-7F4C-5DF6-30F7
    submit(const radio::RadioCommand& command,
           core::Instant<core::ms> until) override
    {
        note(command, until);
        if (failure) {
            return std::unexpected(*failure);
        }
        return radio::CommandStatus{{}, {}, answer};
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

/// The adapter over the fakes.
// uses-cert: stamp GOLD 9070-19F0-A896-3DA2
struct Rig {
    ScriptedQueue queue;
    StillClock clock;
    radio_test::FakeAnalog analog;
    radio_api::CalibrationControlAdapter adapter{queue, clock, analog};

    /// A measure of one station in band.
    // uses-cert: stamp GOLD F025-A498-A564-0C3B
    [[nodiscard]] std::expected<api::CrystalProposalView, Failure> measure()
    {
        return adapter.measureCrystal(
            {kInBand, std::nullopt, api::InterruptChoice::Keep});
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
    // uses-cert: stamp GOLD 3F92-4C70-FA97-860B
    [[nodiscard]] std::expected<api::CrystalAppliedView, Failure> apply()
    {
        return adapter.applyCrystal(
            {api::CrystalBiasSetting::make(radio_api_test::kBiasSetting)
                 .value(),
             radio_api_test::kAccepted,
             api::CrystalTrimSetting::make(radio_api_test::kTrimSetting)
                 .value()});
    }
};

}  // namespace

// uses-cert: stamp GOLD 79AF-1A34-808E-81B7
TEST(CalibrationAdapter, MapsAProposalWithinTheMeasureBudget)
{
    Rig rig;
    rig.queue.answer = radio_api_test::kProposal;
    const auto view = rig.measure();
    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->measured, radio_api_test::kMeasured);
    EXPECT_EQ(view->stations, api::StationsView::Two);
    EXPECT_EQ(view->restore, api::RestoreView::Ok);
    EXPECT_EQ(rig.queue.deadline, radio_api_test::kMeasureDeadline);
}

// uses-cert: stamp GOLD BBA5-AD51-2260-5802
TEST(CalibrationAdapter, MapsAReportWithinTheApplyBudget)
{
    Rig rig;
    rig.propose();
    const auto view = rig.apply();
    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->persisted, api::PersistedView::NotPersisted);
    EXPECT_EQ(view->restore, api::RestoreView::Failed);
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

// uses-cert: stamp GOLD 25E7-B07A-6CCC-AA2E
TEST(CalibrationAdapter, RefusesValuesOutsideTheRadioWithoutAsking)
{
    Rig rig;
    const auto far = rig.adapter.measureCrystal(
        {kInBand, radio_api_test::kOutOfBand, api::InterruptChoice::Keep});
    const auto wide = rig.adapter.applyCrystal(
        {std::nullopt, radio_api_test::kRefused, std::nullopt});
    ASSERT_FALSE(far.has_value());
    ASSERT_FALSE(wide.has_value());
    EXPECT_EQ(far.error(), Failure::Rejected);
    EXPECT_EQ(wide.error(), Failure::Rejected);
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
