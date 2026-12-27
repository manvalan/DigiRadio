// uses-cert: stamp-file GOLD 0394-909D-B405-9098
/// @file
/// The long operations.

#include "radio/radio_operations.hpp"

namespace radio {

namespace {

/// What the jobs work with.
// uses-cert: stamp GOLD 075C-7510-0074-F016
ScanContext contextOf(RadioHardware& radio, const OperationParts& parts)
{
    // The receiver is rebuilt in place when the chip restarts, so the
    // reference stays good.
    return {radio, parts.scan.box, parts.scan.clock, parts.calibration.delay,
            radio.tuners.fm()};
}

}  // namespace

// uses-cert: stamp GOLD C5D1-E8B2-69C4-0CAA
RadioOperations::RadioOperations(RadioHardware& radio,
                                 const OperationParts& parts) noexcept
    : calibrator_(radio, parts.calibration),
      jobs_(contextOf(radio, parts)),
      scans_(contextOf(radio, parts), jobs_),
      desk_(radio, parts.writes)
{
}

// uses-cert: stamp GOLD 1409-D48F-F33A-2926
CrystalCalibrator& RadioOperations::calibration() noexcept
{
    return calibrator_;
}

// uses-cert: stamp GOLD 938D-4405-D470-D0A2
ScanRunner& RadioOperations::scans() noexcept
{
    return scans_;
}

// uses-cert: stamp GOLD 94EB-AE00-4DB8-97D5
RadioStatus RadioOperations::calibrate(
    const command::Calibration& request,
    std::optional<CalibrationOutcome>& calibration)
{
    if (activity() == ScanActivity::Running) {
        calibration = std::unexpected(XtalError::Listening);
        return std::unexpected(RadioError::Busy);
    }
    calibration = calibrator_.run(request);
    return {};
}

// uses-cert: stamp GOLD A3E9-04A1-D79E-0687
ScanActivity RadioOperations::activity() const noexcept
{
    return scans_.activity();
}

// uses-cert: stamp GOLD 3F6F-C428-DB5D-F568
RadioStatus RadioOperations::property(const command::ChipProperty& request)
{
    if (activity() == ScanActivity::Running) {
        return std::unexpected(RadioError::Busy);
    }
    return desk_.run(request);
}

// uses-cert: stamp GOLD 5534-4B48-3703-19B6
std::optional<ChipAnswer> RadioOperations::propertyAnswer() const noexcept
{
    return desk_.answer();
}

}  // namespace radio
