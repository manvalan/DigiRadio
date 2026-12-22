// uses-cert: stamp-file GOLD EC46-E124-5F4A-CCD1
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
// uses-cert: stamp GOLD DC7F-0E35-6A47-2F16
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

    /// Restarts the radio with the values, within the time given, and saves
    /// them in the NVS namespace dr_radio. Only the values of the last
    /// measure are taken: NotMeasured, with nothing written, when there is
    /// none, a restart dropped it or the values differ. The record in the
    /// EEPROM U1 is never written. BootFailed leaves the values before.
    [[nodiscard]] virtual std::expected<CrystalAppliedView,
                                        CalibrationFailure>
    applyCrystal(const CrystalChange& change,
                 core::Delay<core::ms> within) = 0;
};

}  // namespace api
