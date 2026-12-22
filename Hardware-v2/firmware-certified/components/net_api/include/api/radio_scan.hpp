// uses-cert: stamp-file GOLD 70C6-DF43-236B-9520
/// @file
/// Ports through which the HTTP layer reaches the scans.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/scan_views.hpp"

namespace api {

/// The scans that answer when they end, each within the limit of its
/// route. Busy while another one runs.
// uses-cert: stamp GOLD 0BBB-D0AD-CC4E-34CE
class IRadioScan {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRadioScan() = default;

    /// Searches a station; the radio stays on the one found.
    [[nodiscard]] virtual std::expected<SearchView, PortFailure>
    scanStation(const StationSearch& search) = 0;

    /// Lists the stations of a band, then gives back what played.
    [[nodiscard]] virtual std::expected<BandListView, PortFailure> scanBand(
        TunerBand band) = 0;
};

/// The spectrum: started, then read while it runs.
// uses-cert: stamp GOLD 5D08-4D81-45A2-2AEC
class ISpectrum {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISpectrum() = default;

    /// The last published spectrum; it asks nothing of the radio.
    [[nodiscard]] virtual std::expected<SpectrumView, PortFailure>
    snapshot() const = 0;

    /// Starts a sweep of the band. Busy while a scan runs.
    [[nodiscard]] virtual std::expected<void, PortFailure> start(
        TunerBand band) = 0;
};

}  // namespace api
