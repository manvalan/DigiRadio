// uses-cert: stamp-file GOLD 7469-8B47-6353-84A1
/// @file
/// The calibration port the routes are built over before the start builds
/// the radio.
#pragma once

#include <expected>

#include "api/radio_calibration.hpp"

namespace composition {

/// Stands for the calibration port of the radio until the start builds
/// it, as LateCrystalJob does for the crystal job. Before attach() every
/// call answers Unavailable and touches nothing; after it, every call goes
/// to the port.
// uses-cert: stamp GOLD 6A45-AE97-3502-A28B
class LateRadioCalibration final : public api::IRadioCalibration {
public:
    /// Sends every later call to the port; it must outlive this one.
    void attach(api::IRadioCalibration& port) noexcept;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<void, api::PortFailure> saveAntennaCap(
        const api::AntennaCalibration& calibration) override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::CrystalProposalView,
                                api::CalibrationFailure>
    measureCrystal(const api::CrystalMeasureRequest& request,
                   core::Delay<core::ms> within) override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::CrystalAppliedView,
                                api::CalibrationFailure>
    applyCrystal(const api::CrystalChange& change,
                 core::Delay<core::ms> within) override;

private:
    api::IRadioCalibration* port_ = nullptr;
};

}  // namespace composition
