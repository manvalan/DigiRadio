// uses-cert: stamp-file GOLD 44EF-F846-1EE5-13AB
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

// uses-cert: stamp GOLD F6E5-D805-7F44-BFB1
RadioOperations::RadioOperations(RadioHardware& radio,
                                 const OperationParts& parts) noexcept
    : calibrator_(radio, parts.calibration),
      jobs_(contextOf(radio, parts),
            {parts.calibration.settings, parts.scan.crystal}),
      scans_(contextOf(radio, parts), jobs_)
{
}

// uses-cert: stamp GOLD C9E3-ACB4-ECA5-A75D
CrystalCalibrator& RadioOperations::calibration() noexcept
{
    return calibrator_;
}

// uses-cert: stamp GOLD F202-B60C-AEF9-7615
ScanRunner& RadioOperations::scans() noexcept
{
    return scans_;
}

// uses-cert: stamp GOLD 09F9-2123-2B57-89FB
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

// uses-cert: stamp GOLD 4341-021B-55DB-418A
ScanActivity RadioOperations::activity() const noexcept
{
    return scans_.activity();
}

}  // namespace radio
