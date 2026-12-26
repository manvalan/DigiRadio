// uses-cert: stamp-file GOLD 0915-9503-516D-6E14
/// @file
/// The reading of the factory offset of the die sensor.
#include "power/die_calibration.hpp"

#include "power/die_calibration_constants.hpp"

namespace power {

// uses-cert: stamp GOLD A0A0-BD22-361D-6821
DieCalibration parseDieCalibration(
    const platform::PlatformResult<CalibrationWord>& read) noexcept
{
    if (!read.has_value()) {
        return {};
    }
    const std::uint32_t field = read->bits & kTempCalFieldMask;
    const auto size = core::TemperatureInterval<core::ddegC>{
        static_cast<core::ddegC::Rep>(field & kTempCalMagnitudeMask)};
    if (size.value() == 0) {
        return {.word = *read};
    }
    if (size > kDieOffsetPlausible) {
        return {.state = CalibrationState::Invalid, .word = *read};
    }
    const bool negative = (field & kTempCalSignMask) != 0;
    return {.state = CalibrationState::Read,
            .word = *read,
            .offset = negative ? core::TemperatureInterval<core::ddegC>{
                                     -size.value()}
                               : size};
}

}  // namespace power
