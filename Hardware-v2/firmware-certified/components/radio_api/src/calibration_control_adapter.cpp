// uses-cert: stamp-file GOLD 4549-E1EC-53A3-8A33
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
// uses-cert: stamp GOLD 12BE-F846-3FD3-29F1
api::CalibrationFailure refusalOf(const radio::RadioStatus& outcome) noexcept
{
    const bool busy = !outcome && outcome.error() == radio::RadioError::Busy;
    return busy ? api::CalibrationFailure::Busy
                : api::CalibrationFailure::Unavailable;
}

}  // namespace

// uses-cert: stamp GOLD 4FA0-E319-67F7-49D7
CalibrationControlAdapter::CalibrationControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock,
    const radio::IAnalogState& analog,
    radio::IAntennaCapStore& antennas) noexcept
    : queue_(queue), clock_(clock), analog_(analog), antennas_(antennas)
{
}

std::expected<void, api::PortFailure>
// uses-cert: stamp GOLD 4898-425B-C11D-9C44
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
// uses-cert: stamp GOLD 686B-2399-D819-F5E2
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
// uses-cert: stamp GOLD C4E8-3C5C-765B-5244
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
// uses-cert: stamp GOLD 2ECF-18BA-6B05-CF58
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
// uses-cert: stamp GOLD 7809-D449-673B-018A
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
