// uses-cert: stamp-file GOLD B002-844F-29D4-8B57
/// @file
/// The scan port before and after the radio exists.
#include "composition/late_radio_scan.hpp"

namespace composition {
namespace {

/// What a call answers while no radio is attached.
constexpr auto kNoRadio = std::unexpected(api::PortFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD E8D2-2B2B-1491-4A6D
void LateRadioScan::attach(api::IRadioScan& scans) noexcept
{
    scans_ = &scans;
}

// uses-cert: stamp GOLD D205-EDE4-4AEE-5D7E
std::expected<api::ScanOutcome, api::PortFailure> LateRadioScan::scanStation(
    const api::ScanRequest& request, core::Delay<core::ms> within)
{
    if (scans_ == nullptr) {
        return kNoRadio;
    }
    return scans_->scanStation(request, within);
}

// uses-cert: stamp GOLD 42F0-DF4E-B571-21BF
std::expected<api::BandScanView, api::PortFailure> LateRadioScan::scanBand(
    api::TunerBand band, core::Delay<core::ms> within)
{
    if (scans_ == nullptr) {
        return kNoRadio;
    }
    return scans_->scanBand(band, within);
}

}  // namespace composition
