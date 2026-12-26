// uses-cert: stamp-file GOLD 2ACE-F15B-3A5B-CDE0
/// @file
/// The reading of the die calibration word from the eFuse.

#include "power_shell/idf_die_calibration.hpp"

#include "esp_efuse.h"
#include "esp_idf_version.h"
#include "power/die_calibration_constants.hpp"
#include "power_shell/power_shell_constants.hpp"

// From ESP-IDF v6.1.1 the driver subtracts the offset itself: this read
// would subtract it a second time (taratura-temperatura-chip.md, 8.3).
static_assert(ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(
                  power_shell::kIdfCalibratesMajor,
                  power_shell::kIdfCalibratesMinor,
                  power_shell::kIdfCalibratesPatch),
              "this ESP-IDF calibrates the die sensor: use its driver");

namespace power_shell {

// uses-cert: stamp GOLD D968-A79B-DAE1-6D1C
power::CalibrationWord readDieCalibrationWord() noexcept
{
    return power::CalibrationWord{
        esp_efuse_read_reg(EFUSE_BLK2, power::kTempCalWord)};
}

}  // namespace power_shell
