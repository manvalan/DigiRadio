// uses-cert: stamp-file GOLD 99BB-603C-CE37-B914
/// @file
/// Words of the readings the start steps record. Values only.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "platform/platform_error.hpp"
#include "platform/platform_error_names.hpp"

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

/// Detail of a failed step, indexed by platform::PlatformError.
inline constexpr const auto& kErrorDetails = platform::kPlatformErrorNames;

}  // namespace composition
