// uses-cert: stamp-file GOLD 0A68-D6A0-A40B-93C1
/// @file
/// A whole measure and the values it proposes.
#pragma once

#include <expected>

#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/offset_sampler.hpp"
#include "radio/radio_desk.hpp"

namespace radio {

/// Measures and proposes. It stores nothing.
// uses-cert: stamp GOLD F18C-A23C-A1A9-A758
class CrystalMeasurement {
public:
    /// All must outlive the measurement.
    CrystalMeasurement(RadioDesk& desk,
                       const CrystalSettings& settings,
                       IDelay& delay) noexcept;

    /// The proposal. Listening when the radio is tuned and the request does
    /// not allow to interrupt it. What played is given back also after a
    /// failure.
    [[nodiscard]] std::expected<CrystalProposal, XtalError> run(
        const command::MeasureCrystal& request);

private:
    /// The error of the station or of the two.
    [[nodiscard]] OffsetResult measureStations(
        const command::MeasureCrystal& request);

    RadioDesk& desk_;
    OffsetSampler sampler_;
    const CrystalSettings& settings_;
};

}  // namespace radio
