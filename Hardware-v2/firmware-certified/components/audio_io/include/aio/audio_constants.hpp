// uses-cert: stamp-file GOLD 2042-121F-8F92-5E33
/// @file
/// Format and timing values of the ESP32 I2S link. This file holds values
/// only, so that every number has one name.
#pragma once

#include <cstdint>

namespace aio {

/// Sample rate, in hertz, set by the ADAU codec that masters the bus.
constexpr std::uint32_t kI2sSampleRateHz = 48000;
/// Width, in bits, of one slot of the Philips I2S frame.
constexpr std::uint8_t kI2sSlotBits = 32;
/// Slots in one frame: left and right.
constexpr std::uint8_t kI2sSlotCount = 2;
/// Longest wait, in milliseconds, of one read or write. Without the codec
/// clock a slave channel moves no data, so no wait may be endless.
constexpr std::uint32_t kI2sIoTimeoutMs = 100;

}  // namespace aio
