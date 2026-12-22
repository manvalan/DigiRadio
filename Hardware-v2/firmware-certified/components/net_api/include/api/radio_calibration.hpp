// uses-cert: stamp-file GOLD 7CC0-7D21-8BC0-755D
/// @file
/// Port to the radio calibrations, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/calibration_failure.hpp"
#include "api/calibration_views.hpp"
#include "api/crystal_views.hpp"
#include "api/port_failure.hpp"
#include "core/quantity.hpp"

namespace api {

/// Stores the calibrations of the board. It writes the NVS only, never an
/// EEPROM, and never powers the analog section.
// uses-cert: stamp GOLD F7BB-B074-5EB9-EB48
class IRadioCalibration {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRadioCalibration() = default;

    /// Keeps the setting in the NVS as the default of its band and uses it
    /// from the next tune, within kPortReplyTimeoutMs. StoreFailed when it
    /// could not be saved.
    [[nodiscard]] virtual std::expected<void, PortFailure> saveAntennaCap(
        const AntennaCalibration& calibration) = 0;

    /// Measures the offset of the crystal against the stations, within the
    /// time given, and proposes new values. It stores nothing; the port
    /// keeps the proposal. Listening when the radio plays and the policy
    /// does not let it stop; what played is restored.
    [[nodiscard]] virtual std::expected<CrystalProposalView,
                                        CalibrationFailure>
    measureCrystal(const CrystalMeasureRequest& request,
                   core::Delay<core::ms> within) = 0;
};

}  // namespace api
