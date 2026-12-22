// uses-cert: stamp-file GOLD 4F1E-39A4-3876-031A
/// @file
/// The long operations.

#include "radio/radio_operations.hpp"

namespace radio {

namespace {

/// What the jobs work with.
// uses-cert: stamp GOLD 2BDB-7622-764D-5A9B
ScanContext contextOf(RadioHardware& radio, const OperationParts& parts)
{
    // The receiver is rebuilt in place when the chip restarts, so the
    // reference stays good.
    return {radio, parts.scan.box, parts.scan.clock, parts.calibration.delay,
            radio.tuners.fm()};
}

}  // namespace

// uses-cert: stamp GOLD 7ED0-02DF-217F-DFB0
RadioOperations::RadioOperations(RadioHardware& radio,
                                 const OperationParts& parts) noexcept
    : calibrator_(radio, parts.calibration),
      jobs_(contextOf(radio, parts)),
      scans_(contextOf(radio, parts), jobs_)
{
}

// uses-cert: stamp GOLD 8063-F74A-D0FC-EC22
CrystalCalibrator& RadioOperations::calibration() noexcept
{
    return calibrator_;
}

// uses-cert: stamp GOLD 0A0D-C7D3-90B3-B08C
ScanRunner& RadioOperations::scans() noexcept
{
    return scans_;
}

// uses-cert: stamp GOLD 6907-457A-F417-B8C2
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

// uses-cert: stamp GOLD 378A-885F-9D76-554A
ScanActivity RadioOperations::activity() const noexcept
{
    return scans_.activity();
}

}  // namespace radio
