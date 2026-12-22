// uses-cert: stamp-file GOLD B960-2403-161F-F902
/// @file
/// The calibration port over the queue of the radio task.

#include "radio_api/calibration_control_adapter.hpp"

#include <variant>

#include "radio_api/calibration_map.hpp"

namespace radio_api {

namespace {

/// Why the radio task did not even start the calibration: a scan holds it,
/// or it cannot serve.
// uses-cert: stamp GOLD 12BE-F846-3FD3-29F1
api::CalibrationFailure refusalOf(const radio::RadioStatus& outcome) noexcept
{
    const bool busy = !outcome && outcome.error() == radio::RadioError::Busy;
    return busy ? api::CalibrationFailure::Busy
                : api::CalibrationFailure::Unavailable;
}

}  // namespace

// uses-cert: stamp GOLD 3FA0-3DA2-B9D8-8A1F
CalibrationControlAdapter::CalibrationControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock,
    const radio::IAnalogState& analog) noexcept
    : queue_(queue), clock_(clock), analog_(analog)
{
}

std::expected<void, api::PortFailure>
// uses-cert: stamp GOLD 89B1-B886-0FDE-648D
CalibrationControlAdapter::saveAntennaCap(const api::AntennaCalibration&)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD 7B6A-7D24-B7D8-1BCE
CalibrationControlAdapter::measureCrystal(
    const api::CrystalMeasureRequest& request, core::Delay<core::ms> within)
{
    const core::PowerEpoch measured = analog_.powerCycles();
    const auto answer = measureCommandOf(request).and_then(
        [&](const radio::command::MeasureCrystal& command) {
            return run(command, within);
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
// uses-cert: stamp GOLD 0219-B282-822A-FBBB
CalibrationControlAdapter::applyCrystal(const api::CrystalChange& change,
                                        core::Delay<core::ms> within)
{
    return applyCommandOf(change)
        .and_then([&](const radio::command::ApplyCrystal& command) {
            return confirmed(command);
        })
        .and_then([&](const radio::command::ApplyCrystal& command) {
            return run(command, within);
        })
        .transform([&](const auto& answer) {
            memory_.forget();
            return appliedViewOf(std::get<radio::ApplyReport>(answer));
        });
}

std::expected<radio::command::ApplyCrystal, api::CalibrationFailure>
// uses-cert: stamp GOLD A76F-0EF9-E682-13DF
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
// uses-cert: stamp GOLD A01B-1F5B-982D-5A14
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
        return std::unexpected(refusalOf(answer->outcome));
    }
    return answer->calibration->transform_error(calibrationFailureOf);
}

}  // namespace radio_api
