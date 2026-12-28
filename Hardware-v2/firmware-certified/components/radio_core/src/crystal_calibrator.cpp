// uses-cert: stamp-file GOLD ECEB-1E48-ABE5-042D
/// @file
/// The routing of the calibration commands.

#include "radio/crystal_calibrator.hpp"

#include <type_traits>
#include <variant>

namespace radio {

// uses-cert: stamp GOLD 94C6-AFDD-F7FA-3A41
CrystalCalibrator::CrystalCalibrator(RadioHardware& radio,
                                     const CalibrationParts& parts) noexcept
    : desk_(radio, parts.delay),
      measurement_(desk_, parts.settings, parts.delay),
      apply_(desk_, parts.settings, parts.store),
      factory_(parts.settings, parts.store, parts.fallback)
{
}

// uses-cert: stamp GOLD 2712-0D9F-455F-DBEE
CalibrationOutcome CrystalCalibrator::run(
    const command::Calibration& request)
{
    if (const auto* measure =
            std::get_if<command::MeasureCrystal>(&request)) {
        return measurement_.run(*measure);
    }
    if (const auto* values = std::get_if<command::ApplyCrystal>(&request)) {
        return apply_.run(*values);
    }
    return factory_.run();
}

}  // namespace radio
