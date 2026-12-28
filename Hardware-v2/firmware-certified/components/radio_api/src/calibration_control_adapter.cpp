// uses-cert: stamp-file GOLD 6A15-EA72-4CF8-B773
/// @file
/// The calibration port over the queue of the radio task.

#include "radio_api/calibration_control_adapter.hpp"

#include <variant>

#include "radio_api/calibration_map.hpp"

namespace radio_api {

namespace {

static_assert(api::kAntcapRange.max == radio::kAntCapMax,
              "the HTTP range and the chip range of ANTCAP must agree");

/// Why the radio task did not even start the calibration: a scan holds it,
/// or it cannot serve.
// uses-cert: stamp GOLD 6A6F-D4A5-C674-F5B0
api::CalibrationFailure refusalOf(const radio::RadioStatus& outcome) noexcept
{
    const bool busy = !outcome && outcome.error() == radio::RadioError::Busy;
    return busy ? api::CalibrationFailure::Busy
                : api::CalibrationFailure::Unavailable;
}

}  // namespace

// uses-cert: stamp GOLD AD5D-AB3B-A716-6423
CalibrationControlAdapter::CalibrationControlAdapter(
    const CalibrationAdapterPorts& ports) noexcept
    : ports_(ports)
{
}

std::expected<void, api::PortFailure>
// uses-cert: stamp GOLD 220A-79C9-A4AE-11F2
CalibrationControlAdapter::saveAntennaCap(
    const api::AntennaCalibration& calibration)
{
    const auto capacitor =
        radio::AntennaCapacitor::make(calibration.cap.value().value());
    if (!capacitor) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    const radio::Band band = calibration.band == api::TunerBand::Dab
                                 ? radio::Band::Dab
                                 : radio::Band::Fm;
    if (!ports_.antennas.save(band, *capacitor)) {
        return std::unexpected(api::PortFailure::StoreFailed);
    }
    return {};
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD 9542-A210-8137-F1AF
CalibrationControlAdapter::measureCrystal(
    const api::CrystalMeasureRequest& request, core::Delay<core::ms> within)
{
    const core::PowerEpoch measured = ports_.analog.powerCycles();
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
// uses-cert: stamp GOLD BD7D-2327-4BDA-FBF0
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
// uses-cert: stamp GOLD 968F-3C99-A292-99CD
CalibrationControlAdapter::confirmed(
    const radio::command::ApplyCrystal& command) const
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(api::CalibrationFailure::AnalogOff);
    }
    if (ports_.scans.report().state == radio::ScanState::Running) {
        // Before the proposal: a job under way leaves none to confirm.
        return std::unexpected(api::CalibrationFailure::Busy);
    }
    if (!memory_.confirms(command, ports_.analog.powerCycles()) &&
        !ports_.job.confirms(command)) {
        return std::unexpected(api::CalibrationFailure::NotMeasured);
    }
    return command;
}

std::expected<radio::CalibrationOutcome::value_type,
              api::CalibrationFailure>
// uses-cert: stamp GOLD 0F7B-B3A3-8911-2992
CalibrationControlAdapter::run(const radio::command::Calibration& request,
                               core::Delay<core::ms> budget)
{
    const core::Instant<core::ms> deadline = ports_.clock.now() + budget;
    const auto answer = ports_.queue.submit(request, deadline);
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
