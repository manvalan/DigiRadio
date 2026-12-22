// uses-cert: stamp-file GOLD D9DA-02FC-C578-869A
/// @file
/// The calibration port over the queue of the radio task.

#include "radio_api/calibration_control_adapter.hpp"

#include <variant>

#include "radio_api/calibration_map.hpp"
#include "radio_api/reply_budget_constants.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 08DD-F97A-91ED-FE85
CalibrationControlAdapter::CalibrationControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock) noexcept
    : queue_(queue), clock_(clock)
{
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD 05D2-DE69-F55F-7D4B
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
// uses-cert: stamp GOLD 0BB0-17DA-DC81-64AF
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
// uses-cert: stamp GOLD 1E28-82A2-3E6C-587A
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
