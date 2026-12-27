// uses-cert: stamp-file GOLD 8929-09E8-092D-C359
/// @file
/// The words of platform::PlatformError, as health and diagnostics write
/// them. Values only.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>
#include <utility>

#include "platform/platform_error.hpp"

namespace platform {

/// Number of values of PlatformError: Denied stays the last one.
inline constexpr std::size_t kPlatformErrorCount =
    std::to_underlying(PlatformError::Denied) + 1;

/// The word of each PlatformError, in its order.
inline constexpr std::array<std::string_view, kPlatformErrorCount>
    kPlatformErrorNames = {"timeout",        "nack",         "busy",
                           "bad_argument",   "not_powered",  "driver",
                           "ota_in_progress", "wrong_device", "write_protected",
                           "charger_not_identified", "battery_critical",
                           "restart_pending", "denied"};

}  // namespace platform
