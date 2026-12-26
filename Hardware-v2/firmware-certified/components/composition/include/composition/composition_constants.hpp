// uses-cert: stamp-file GOLD 326C-FF77-858E-F183
/// @file
/// Words of the readings the start steps record. Values only.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "platform/platform_error.hpp"

namespace composition {

/// Rate the DSP works at: the I2S input of the BT1058 must be at it.
inline constexpr std::uint32_t kBtI2sRateHz = 48000;

/// Detail of the "bt" check when that input is at another rate.
inline constexpr std::string_view kBtRateMismatchDetail =
    "i2s_rate_mismatch";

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
                     "restart_pending", "gauge_absent", "denied"};

}  // namespace composition
