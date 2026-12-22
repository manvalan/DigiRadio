// uses-cert: stamp-file GOLD 7ADB-96BF-3224-F41A
/// @file
/// Words of the readings the start steps record. Values only.
#pragma once

#include <array>
#include <string_view>

#include "platform/platform_error.hpp"

namespace composition {

/// Detail of a step that passed.
inline constexpr std::string_view kPassedDetail = "ok";

/// Detail of a step whose I2C bus did not open.
inline constexpr std::string_view kNoBusDetail = "i2c_bus_not_open";

/// Number of values of platform::PlatformError.
inline constexpr std::size_t kPlatformErrorCount = 10;

/// Detail of a failed step, indexed by platform::PlatformError.
inline constexpr std::array<std::string_view, kPlatformErrorCount>
    kErrorDetails = {"timeout",        "nack",         "busy",
                     "bad_argument",   "not_powered",  "driver",
                     "ota_in_progress", "wrong_device", "write_protected",
                     "denied"};

/// Body of a route whose part of the firmware this image does not compose
/// yet: the route exists, the answer says so.
inline constexpr char kNotComposedBody[] = R"({"error":"not_composed"})";

}  // namespace composition
