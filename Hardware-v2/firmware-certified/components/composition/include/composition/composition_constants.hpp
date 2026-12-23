// uses-cert: stamp-file GOLD CB4E-005A-6B35-F40C
/// @file
/// Words of the readings the start steps record. Values only.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "platform/platform_error.hpp"

namespace composition {

/// Detail of a step that passed.
inline constexpr std::string_view kPassedDetail = "ok";

/// Detail of a step whose I2C bus did not open.
inline constexpr std::string_view kNoBusDetail = "i2c_bus_not_open";

/// Number of values of platform::PlatformError: Denied stays the last one.
inline constexpr std::size_t kPlatformErrorCount =
    std::to_underlying(platform::PlatformError::Denied) + 1;

/// Detail of a failed step, indexed by platform::PlatformError.
inline constexpr std::array<std::string_view, kPlatformErrorCount>
    kErrorDetails = {"timeout",        "nack",         "busy",
                     "bad_argument",   "not_powered",  "driver",
                     "ota_in_progress", "wrong_device", "write_protected",
                     "charger_not_identified", "battery_critical",
                     "denied"};

}  // namespace composition
