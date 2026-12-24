// uses-cert: stamp-file GOLD 9324-3ADC-68DB-6CCE
/// @file
/// The scan port the routes are built over before the start builds the
/// radio.
#pragma once

#include <expected>

#include "api/radio_scan.hpp"

namespace composition {

/// Stands for the scans of the tuner until the start builds the radio, as
/// LateTunerControl does for the tuner. Before attach() every call answers
/// Unavailable and touches nothing; after it, every call goes to the scans.
// uses-cert: stamp GOLD F9E8-CAA9-ED3F-5041
class LateRadioScan final : public api::IRadioScan {
public:
    /// Sends every later call to the scans; they must outlive this port.
    void attach(api::IRadioScan& scans) noexcept;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::ScanOutcome, api::PortFailure>
    scanStation(const api::ScanRequest& request,
                core::Delay<core::ms> within) override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::BandScanView, api::PortFailure> scanBand(
        api::TunerBand band, core::Delay<core::ms> within) override;

private:
    api::IRadioScan* scans_ = nullptr;
};

}  // namespace composition
