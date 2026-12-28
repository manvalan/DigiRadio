// uses-cert: stamp-file GOLD F945-3832-58B4-25D1
/// @file
/// The radio behind the port of the antenna curve.
#pragma once

#include "api/antenna_curve.hpp"
#include "radio/analog_state.hpp"
#include "radio/varactor_line.hpp"
#include "radio_api/scan_call.hpp"

namespace radio_api {

/// What the curve port is built over. All must outlive it.
// uses-cert: stamp GOLD D8B6-58D0-7CAB-E507
struct CurveAdapterPorts {
    /// The scans of the radio task and their data.
    ScanCall& scans;
    /// Whether the analog side is on.
    const radio::IAnalogState& analog;
    /// The record of the DAB line.
    radio::IVaractorStore& store;
};

/// Implements the curve port over the scan slot of the radio task. Reads
/// come from the published data only; a proposal lives in that data, so
/// only one of this boot is ever applied. It never powers the analog side.
// uses-cert: stamp GOLD D297-C9F2-6B2B-DFD1
class AntennaCurveAdapter final : public api::IAntennaCurve {
public:
    /// Over the ports.
    explicit AntennaCurveAdapter(const CurveAdapterPorts& ports) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<api::CurveJobView, api::JobFailure>
    snapshot() const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::JobFailure> start(
        const api::CurveChannels& channels) override;

    /// See the interface: only a curve that runs is cancelled.
    [[nodiscard]] std::expected<void, api::JobFailure> cancel() override;

    /// See the interface.
    [[nodiscard]] std::expected<api::VaractorInUseView, api::JobFailure>
    apply() override;

    /// See the interface.
    [[nodiscard]] std::expected<api::VaractorInUseView, api::JobFailure>
    factory() override;

private:
    /// The line in use now.
    [[nodiscard]] api::VaractorInUseView inUse() const noexcept;

    ScanCall& scans_;
    const radio::IAnalogState& analog_;
    radio::IVaractorStore& store_;
    radio::VaractorResolver resolver_;
};

}  // namespace radio_api
