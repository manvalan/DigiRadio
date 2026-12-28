// uses-cert: stamp-file GOLD 666B-ACE1-4E05-4FF1
/// @file
/// Carries out the calibration commands.
#pragma once

#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/crystal_apply.hpp"
#include "radio/crystal_factory.hpp"
#include "radio/crystal_measurement.hpp"
#include "radio/radio_desk.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/radio_parts.hpp"

namespace radio {

/// The calibration on the radio task. The service calls it only when the
/// chip may be used.
// uses-cert: stamp GOLD 6509-1FFB-2BF9-2A6D
class CrystalCalibrator {
public:
    /// The hardware and the parts must outlive the calibrator.
    CrystalCalibrator(RadioHardware& radio,
                      const CalibrationParts& parts) noexcept;

    /// Measures, applies values, or forgets the NVS record.
    [[nodiscard]] CalibrationOutcome run(
        const command::Calibration& request);

private:
    RadioDesk desk_;
    CrystalMeasurement measurement_;
    CrystalApply apply_;
    CrystalFactory factory_;
};

}  // namespace radio
