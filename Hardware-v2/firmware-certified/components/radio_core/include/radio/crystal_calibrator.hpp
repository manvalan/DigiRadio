// uses-cert: stamp-file GOLD A4FA-AD09-372F-CB4E
/// @file
/// Carries out the calibration commands.
#pragma once

#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/crystal_apply.hpp"
#include "radio/crystal_measurement.hpp"
#include "radio/radio_desk.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/radio_parts.hpp"

namespace radio {

/// The calibration on the radio task. The service calls it only when the
/// chip may be used.
// uses-cert: stamp GOLD 6C9A-2DC6-F8EA-18FC
class CrystalCalibrator {
public:
    /// The hardware and the parts must outlive the calibrator.
    CrystalCalibrator(RadioHardware& radio,
                      const CalibrationParts& parts) noexcept;

    /// Measures, or applies values.
    [[nodiscard]] CalibrationOutcome run(
        const command::Calibration& request);

private:
    RadioDesk desk_;
    CrystalMeasurement measurement_;
    CrystalApply apply_;
};

}  // namespace radio
