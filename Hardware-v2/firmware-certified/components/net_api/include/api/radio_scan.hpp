// uses-cert: stamp-file GOLD 057E-7C21-BF3B-2A60
/// @file
/// Port to the scans of the tuner, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/scan_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// Searches the air. Both calls block, run on the long worker, and never
/// switch the analog supply on: with the supply off they answer AnalogOff.
/// Neither writes the saved stations.
// uses-cert: stamp GOLD 7894-DC87-09FC-674D
class IRadioScan {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRadioScan() = default;

    /// Looks for one station; Timeout past `within`.
    [[nodiscard]] virtual std::expected<ScanOutcome, PortFailure> scanStation(
        const ScanRequest& request, core::Delay<core::ms> within) = 0;

    /// Lists the stations of the band. At `within` it stops and answers what
    /// it found, marked Incomplete.
    [[nodiscard]] virtual std::expected<BandScanView, PortFailure> scanBand(
        TunerBand band, core::Delay<core::ms> within) = 0;
};

}  // namespace api
