// uses-cert: stamp-file GOLD 5291-76E6-D2DF-580F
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

// uses-cert: stamp GOLD 8137-EB18-FE09-8524
CalibrationControlAdapter::CalibrationControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock,
    const radio::IAnalogState& analog,
    radio::IAntennaCapStore& antennas) noexcept
    : queue_(queue), clock_(clock), analog_(analog), antennas_(antennas)
{
}

std::expected<void, api::PortFailure>
// uses-cert: stamp GOLD 18C6-952B-B900-1E90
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
    if (!antennas_.save(band, *capacitor)) {
        return std::unexpected(api::PortFailure::StoreFailed);
    }
    return {};
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD 5EF4-1D88-C745-8FD0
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
// uses-cert: stamp GOLD 8E9E-0C59-F3BB-576E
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
// uses-cert: stamp GOLD BD91-1776-F83E-D17E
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
// uses-cert: stamp GOLD B03D-AB15-2C46-8BCD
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
