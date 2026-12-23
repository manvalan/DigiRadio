// uses-cert: stamp-file GOLD 2F8F-1A08-AAC7-C66B
/// @file
/// The scan port before and after the radio exists.
#include "composition/late_radio_scan.hpp"

namespace composition {
namespace {

/// What a call answers while no radio is attached.
constexpr auto kNoRadio = std::unexpected(api::PortFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD 2351-8E9B-B1BC-44B3
void LateRadioScan::attach(api::IRadioScan& scans) noexcept
{
    scans_ = &scans;
}

// uses-cert: stamp GOLD 5367-D703-DF90-773F
std::expected<api::ScanOutcome, api::PortFailure> LateRadioScan::scanStation(
    const api::ScanRequest& request, core::Delay<core::ms> within)
{
    if (scans_ == nullptr) {
        return kNoRadio;
    }
    return scans_->scanStation(request, within);
}

// uses-cert: stamp GOLD 2091-7A2D-EF1D-B4B7
std::expected<api::BandScanView, api::PortFailure> LateRadioScan::scanBand(
    api::TunerBand band, core::Delay<core::ms> within)
{
    if (scans_ == nullptr) {
        return kNoRadio;
    }
    return scans_->scanBand(band, within);
}

}  // namespace composition
