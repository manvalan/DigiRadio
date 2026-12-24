// uses-cert: stamp-file GOLD 3093-988A-51BA-7872
/// @file
/// The radio behind the scan ports of the HTTP layer.
#pragma once

#include "api/radio_scan.hpp"
#include "api/spectrum.hpp"
#include "radio/analog_state.hpp"
#include "radio_api/scan_call.hpp"

namespace radio_api {

/// Implements the scan ports over the radio task. It never powers the
/// analog side.
// uses-cert: stamp GOLD 0C7A-21F3-A5A8-7961
class RadioScanAdapter final : public api::IRadioScan,
                               public api::ISpectrum {
public:
    /// The call and the state must outlive the adapter.
    RadioScanAdapter(ScanCall& scans,
                     const radio::IAnalogState& analog) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<api::ScanOutcome, api::PortFailure>
    scanStation(const api::ScanRequest& request,
                core::Delay<core::ms> within) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::BandScanView, api::PortFailure> scanBand(
        api::TunerBand band, core::Delay<core::ms> within) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::SpectrumView, api::PortFailure>
    snapshot() const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::PortFailure> start(
        api::TunerBand band) override;

private:
    ScanCall& scans_;
    const radio::IAnalogState& analog_;
};

}  // namespace radio_api
