// uses-cert: stamp-file GOLD 993B-EA8E-8351-D54C
/// @file
/// The routing of the calibration commands.

#include "radio/crystal_calibrator.hpp"

#include <type_traits>
#include <variant>

namespace radio {

// uses-cert: stamp GOLD 78E1-CB7F-80EB-1A4C
CrystalCalibrator::CrystalCalibrator(RadioHardware& radio,
                                     const CalibrationParts& parts) noexcept
    : desk_(radio, parts.delay),
      measurement_(desk_, parts.settings, parts.delay),
      apply_(desk_, parts.settings, parts.store)
{
}

// uses-cert: stamp GOLD 6084-7510-F6CC-6A91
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
