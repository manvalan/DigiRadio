// uses-cert: stamp-file GOLD D612-A7C5-6756-3311
/// @file
/// The sleep of the Wi-Fi station between the type of the core and the one
/// of ESP-IDF. Only the shell sees the ESP-IDF type.
#pragma once

#include "boot/roam_types.hpp"
#include "esp_wifi_types_generic.h"

namespace boot_shell {

/// The ESP-IDF power save type that asks the driver for the sleep.
[[nodiscard]] wifi_ps_type_t driverPowerSave(
    boot::StationPowerSave mode) noexcept;

/// The sleep of the core for the power save type the driver holds. A type
/// this build does not know is the default of the driver, modem sleep.
[[nodiscard]] boot::StationPowerSave stationPowerSave(
    wifi_ps_type_t type) noexcept;

}  // namespace boot_shell
