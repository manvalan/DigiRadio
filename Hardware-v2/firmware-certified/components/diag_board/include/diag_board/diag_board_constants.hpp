// uses-cert: stamp-file GOLD 338D-1175-4E9C-0F61
/// @file
/// Words of the checks of the board. This file holds values only.
#pragma once

#include <array>

namespace diag {

/// Detail of a failed bootSafe(), indexed by platform::PlatformError.
inline constexpr std::array kBootSafeDetails = {
    "bootsafe_timeout",         "bootsafe_nack",
    "bootsafe_busy",            "bootsafe_bad_argument",
    "bootsafe_not_powered",     "bootsafe_driver",
    "bootsafe_ota_in_progress", "bootsafe_wrong_device"};

}  // namespace diag
