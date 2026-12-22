// uses-cert: stamp-file GOLD DED0-4AF8-2FA0-9EB5
/// @file
/// The calibration port over the queue of the radio task.

#include "radio_api/calibration_control_adapter.hpp"

#include <variant>

#include "radio_api/calibration_map.hpp"
#include "radio_api/reply_budget_constants.hpp"

namespace radio_api {

// uses-cert: stamp GOLD E9D8-A71C-11CF-7971
CalibrationControlAdapter::CalibrationControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock,
    const radio::IAnalogState& analog) noexcept
    : queue_(queue), clock_(clock), analog_(analog)
{
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD C0BA-2912-C3B9-8CCC
CalibrationControlAdapter::measureCrystal(
    const api::CrystalMeasureRequest& request)
{
    const core::PowerEpoch measured = analog_.powerCycles();
    const auto answer = measureCommandOf(request).and_then(
        [&](const radio::command::MeasureCrystal& command) {
            return run(command, kMeasureReplyBudget);
        });
    if (!answer) {
        memory_.forget();
        return std::unexpected(answer.error());
    }
    const auto& proposal = std::get<radio::CrystalProposal>(*answer);
    memory_.keep(proposal.proposed, measured);
    return proposalViewOf(proposal);
}

std::expected<api::CrystalAppliedView, api::CalibrationFailure>
// uses-cert: stamp GOLD BEBB-E7A7-B037-5F9C
CalibrationControlAdapter::applyCrystal(const api::CrystalChange& change)
{
    return applyCommandOf(change)
        .and_then([&](const radio::command::ApplyCrystal& command) {
            return confirmed(command);
        })
        .and_then([&](const radio::command::ApplyCrystal& command) {
            return run(command, kApplyReplyBudget);
        })
        .transform([&](const auto& answer) {
            memory_.forget();
            return appliedViewOf(std::get<radio::ApplyReport>(answer));
        });
}

std::expected<radio::command::ApplyCrystal, api::CalibrationFailure>
// uses-cert: stamp GOLD CB80-291C-1C3E-D503
CalibrationControlAdapter::confirmed(
    const radio::command::ApplyCrystal& command) const
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::CalibrationFailure::AnalogOff);
    }
    if (!memory_.confirms(command, analog_.powerCycles())) {
        return std::unexpected(api::CalibrationFailure::NotMeasured);
    }
    return command;
}

std::expected<radio::CalibrationOutcome::value_type,
              api::CalibrationFailure>
// uses-cert: stamp GOLD 700A-8A12-3A8C-670E
CalibrationControlAdapter::run(const radio::command::Calibration& request,
                               core::Delay<core::ms> budget)
{
    const core::Instant<core::ms> deadline = clock_.now() + budget;
    const auto answer = queue_.submit(request, deadline);
    if (!answer) {
        return std::unexpected(answer.error() == QueueFailure::Timeout
                                   ? api::CalibrationFailure::Timeout
                                   : api::CalibrationFailure::Unavailable);
    }
    if (!answer->calibration) {
        return std::unexpected(api::CalibrationFailure::Unavailable);
    }
    return answer->calibration->transform_error(calibrationFailureOf);
}

}  // namespace radio_api
