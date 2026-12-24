// uses-cert: stamp-file GOLD 6100-0899-8B04-A25C
/// @file
/// Values of the tests of the calibration commands.
#pragma once

#include <cstdint>

namespace radio_test {

/// Two stations and their chip units.
constexpr std::uint32_t kFirstStationKhz = 90000;
constexpr std::uint16_t kFirstStationUnits = 9000;
constexpr std::uint32_t kSecondStationKhz = 105000;
constexpr std::uint16_t kSecondStationUnits = 10500;

/// FREQOFF steps of 2 ppm: 20 ppm, 24 ppm (agrees) and 40 ppm (does not).
constexpr std::int8_t kSteps = 10;
constexpr std::int8_t kNearSteps = 12;
constexpr std::int8_t kFarSteps = 20;

/// Error and frequency that follow from kSteps on 19.2 MHz:
/// 19200000 - round(19200000 * 20 * 60 / 100 / 1000000).
constexpr std::int32_t kOneStationPpm = 20;
constexpr std::int32_t kOneStationHertz = 19199770;

/// Mean of the two stations that agree.
constexpr std::int32_t kTwoStationPpm = 22;

/// Bias that the applied values carry, and the one that fails to boot.
constexpr std::uint8_t kAppliedBias = 80;

/// Place of the bias in POWER_UP.
constexpr std::size_t kPowerUpBiasAt = 3;

}  // namespace radio_test
