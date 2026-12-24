// uses-cert: stamp-file GOLD D1A5-8757-7096-138B
/// @file
/// The routing of the calibration commands.

#include "radio/crystal_calibrator.hpp"

#include <type_traits>
#include <variant>

namespace radio {

// uses-cert: stamp GOLD 2F9F-DA4E-33DE-DB25
CrystalCalibrator::CrystalCalibrator(RadioHardware& radio,
                                     const CalibrationParts& parts) noexcept
    : desk_(radio, parts.delay),
      measurement_(desk_, parts.settings, parts.delay),
      apply_(desk_, parts.settings, parts.store)
{
}

// uses-cert: stamp GOLD 8D97-CA2C-E999-3677
CalibrationOutcome CrystalCalibrator::run(
    const command::Calibration& request)
{
    if (const auto* measure =
            std::get_if<command::MeasureCrystal>(&request)) {
        return measurement_.run(*measure);
    }
    return apply_.run(std::get<command::ApplyCrystal>(request));
}

}  // namespace radio
