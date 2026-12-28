// uses-cert: stamp-file GOLD 0B18-BA9E-B2D0-102C
/// @file
/// The calibration port before and after the radio exists.
#include "composition/late_radio_calibration.hpp"

namespace composition {
namespace {

/// What a crystal call answers while no radio is attached.
constexpr auto kNoRadio =
    std::unexpected(api::CalibrationFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD EF1A-3A07-A260-24EE
void LateRadioCalibration::attach(api::IRadioCalibration& port) noexcept
{
    port_ = &port;
}

// uses-cert: stamp GOLD D158-FC3E-7A16-A1F6
std::expected<void, api::PortFailure> LateRadioCalibration::saveAntennaCap(
    const api::AntennaCalibration& calibration)
{
    if (port_ == nullptr) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return port_->saveAntennaCap(calibration);
}

std::expected<api::CrystalProposalView, api::CalibrationFailure>
// uses-cert: stamp GOLD 218D-A1AA-DF46-31CF
LateRadioCalibration::measureCrystal(const api::CrystalMeasureRequest& request,
                                     core::Delay<core::ms> within)
{
    if (port_ == nullptr) {
        return kNoRadio;
    }
    return port_->measureCrystal(request, within);
}

std::expected<api::CrystalAppliedView, api::CalibrationFailure>
// uses-cert: stamp GOLD A09B-EA9F-DE3A-4275
LateRadioCalibration::applyCrystal(const api::CrystalChange& change,
                                   core::Delay<core::ms> within)
{
    if (port_ == nullptr) {
        return kNoRadio;
    }
    return port_->applyCrystal(change, within);
}

}  // namespace composition
