// uses-cert: stamp-file GOLD 99D8-90CB-FB78-14E9
/// @file
/// The calibration port over the queue of the radio task.

#include "radio_api/calibration_control_adapter.hpp"

#include <variant>

#include "radio_api/calibration_map.hpp"
#include "radio_api/reply_budget_constants.hpp"

namespace radio_api {

// uses-cert: stamp GOLD F357-1D8C-65FA-B36D
CalibrationControlAdapter::CalibrationControlAdapter(
    IRadioCommandQueue& queue, const radio::IClockMs& clock) noexcept
    : queue_(queue), clock_(clock)
{
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD 6E50-069D-77F5-6C11
CalibrationControlAdapter::measureCrystal(
    const api::CrystalMeasureRequest& request)
{
    return measureCommandOf(request)
        .and_then([&](const radio::command::MeasureCrystal& command) {
            return run(command, kMeasureReplyBudget);
        })
        .transform([](const auto& answer) {
            return proposalViewOf(
                std::get<radio::CrystalProposal>(answer));
        });
}

std::expected<api::CrystalAppliedView, api::CalibrationFailure>
// uses-cert: stamp GOLD 3D11-C54A-1B88-41A7
CalibrationControlAdapter::applyCrystal(const api::CrystalChange& change)
{
    return applyCommandOf(change)
        .and_then([&](const radio::command::ApplyCrystal& command) {
            return run(command, kApplyReplyBudget);
        })
        .transform([](const auto& answer) {
            return appliedViewOf(std::get<radio::ApplyReport>(answer));
        });
}

std::expected<radio::CalibrationOutcome::value_type,
              api::CalibrationFailure>
// uses-cert: stamp GOLD 51FF-240F-32D0-F688
CalibrationControlAdapter::run(const radio::command::Calibration& request,
                               radio::WaitMs budget)
{
    const radio::Deadline deadline{clock_.nowMs() + budget.count};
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
