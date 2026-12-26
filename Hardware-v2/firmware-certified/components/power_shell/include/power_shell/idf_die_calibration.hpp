// uses-cert: stamp-file GOLD 6542-040D-6994-D9BA
/// @file
/// The factory calibration of the die sensor, read from the eFuse of the
/// ESP32-S31 and never written (taratura-temperatura-chip.md).
#pragma once

#include "power/die_calibration.hpp"

namespace power_shell {

/// The raw word of EFUSE_BLK2 that holds the calibration. A read of the
/// shadow registers: it writes nothing and cannot fail.
[[nodiscard]] power::CalibrationWord readDieCalibrationWord() noexcept;

}  // namespace power_shell
