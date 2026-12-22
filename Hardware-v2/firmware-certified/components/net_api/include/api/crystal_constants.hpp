// uses-cert: stamp-file GOLD EE34-7CBB-05AC-17BC
/// @file
/// Values the POWER_UP command of the radio takes for its crystal.
#pragma once

#include <cstdint>

namespace api {

/// Lowest and highest oscillator bias, in steps of 10 microampere (AN649).
constexpr std::uint8_t kMinCrystalBias = 0;
constexpr std::uint8_t kMaxCrystalBias = 127;

/// Lowest and highest tuning capacitor setting (AN649).
constexpr std::uint8_t kMinCrystalTrim = 0;
constexpr std::uint8_t kMaxCrystalTrim = 63;

/// Lowest and highest crystal frequency taken, in hertz: 19.2 MHz within
/// 50 parts per million.
constexpr std::int32_t kMinCrystalHz = 19199040;
constexpr std::int32_t kMaxCrystalHz = 19200960;

}  // namespace api
