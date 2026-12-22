// uses-cert: stamp-file GOLD F4A6-834E-244A-0ABC
/// @file
/// The radio behind the scan ports of the HTTP layer.
#pragma once

#include "api/radio_scan.hpp"
#include "radio_api/scan_call.hpp"

namespace radio_api {

/// Implements the scan ports over the radio task. It never powers the
/// analog side.
// uses-cert: stamp GOLD 12AC-20A0-0168-4363
class RadioScanAdapter final : public api::IRadioScan,
                               public api::ISpectrum {
public:
    /// The call must outlive the adapter.
    explicit RadioScanAdapter(ScanCall& scans) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<api::SearchView, api::PortFailure>
    scanStation(const api::StationSearch& search) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::BandListView, api::PortFailure> scanBand(
        api::TunerBand band) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::SpectrumView, api::PortFailure>
    snapshot() const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::PortFailure> start(
        api::TunerBand band) override;

private:
    ScanCall& scans_;
};

}  // namespace radio_api
