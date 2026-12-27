// uses-cert: stamp-file GOLD 2A19-C25F-2585-62C4
/// @file
/// The long operations of the radio.
#pragma once

#include "radio/crystal_calibrator.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/property_desk.hpp"
#include "radio/radio_parts.hpp"
#include "radio/scan_job_slot.hpp"
#include "radio/scan_runner.hpp"

namespace radio {

/// Calibration and scans, over one chip.
// uses-cert: stamp GOLD 5C3D-BECF-C53D-2E6D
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

    /// Reads or writes a property. Busy, with nothing done, while a scan
    /// runs.
    [[nodiscard]] RadioStatus property(const command::ChipProperty& request);

    /// What the last property command answered.
    [[nodiscard]] std::optional<ChipAnswer> propertyAnswer() const noexcept;

private:
    CrystalCalibrator calibrator_;
    ScanJobSlot jobs_;
    ScanRunner scans_;
    PropertyDesk desk_;
};

}  // namespace radio
