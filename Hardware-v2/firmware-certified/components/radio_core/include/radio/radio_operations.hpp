// uses-cert: stamp-file GOLD 3172-6E7F-E19F-2C05
/// @file
/// The long operations of the radio.
#pragma once

#include "radio/crystal_calibrator.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/radio_parts.hpp"
#include "radio/scan_job_slot.hpp"
#include "radio/scan_runner.hpp"

namespace radio {

/// Calibration and scans, over one chip.
// uses-cert: stamp GOLD 3347-EAA5-04E2-C608
class RadioOperations {
public:
    /// Both must outlive the operations.
    RadioOperations(RadioHardware& radio,
                    const OperationParts& parts) noexcept;

    /// The calibration.
    [[nodiscard]] CrystalCalibrator& calibration() noexcept;

    /// The scans.
    [[nodiscard]] ScanRunner& scans() noexcept;

    /// Measures or applies the crystal. Busy, with nothing done, while
    /// a scan runs.
    [[nodiscard]] RadioStatus calibrate(
        const command::Calibration& request,
        std::optional<CalibrationOutcome>& calibration);

    /// Whether a scan runs.
    [[nodiscard]] ScanActivity activity() const noexcept;

private:
    CrystalCalibrator calibrator_;
    ScanJobSlot jobs_;
    ScanRunner scans_;
};

}  // namespace radio
