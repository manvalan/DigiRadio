// uses-cert: stamp-file GOLD 9E8E-907B-623D-28BE
/// @file
/// Timing values of the board buses. This file holds values only, so that
/// every number has one name.
#pragma once

#include <cstdint>

namespace platform {

/// Time an I2C transfer may wait for the device before it fails with
/// Timeout, when the caller gives no other limit.
constexpr std::uint32_t kI2cDefaultTimeoutMs = 50;

}  // namespace platform
