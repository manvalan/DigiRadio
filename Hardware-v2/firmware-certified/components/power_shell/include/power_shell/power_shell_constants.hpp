// uses-cert: stamp-file GOLD 244D-7FFB-2E5C-4BED
/// @file
/// Names and values of what the power chapter stores in NVS. Values only.
#pragma once

#include <cstdint>

namespace power_shell {

/// NVS key of the automatic power-on preference, an unsigned 8-bit value.
constexpr char kAnalogAutoKey[] = "analog_auto";

/// Stored value of the preference On.
constexpr std::uint8_t kStoredAutoOn = 1;

/// Stored value of the preference Off.
constexpr std::uint8_t kStoredAutoOff = 0;

/// NVS key of the declared battery, an unsigned 8-bit value.
constexpr char kBatteryFittedKey[] = "battery_fitted";

/// Key of the full charge, in the platform namespace.
constexpr char kFullChargeKey[] = "full_soc";

/// Key of the trace of the last battery shutdown, in the platform
/// namespace: the eight bytes of encodeTrace.
constexpr char kShutdownTraceKey[] = "shutdown_trace";

/// Stored value of a fitted battery.
constexpr std::uint8_t kStoredBatteryFitted = 1;

/// Stored value of no battery.
constexpr std::uint8_t kStoredNoBattery = 0;

/// Lowest die temperature the sensor range must cover, in degrees Celsius:
/// below the cold stop of temperature_constants.hpp with margin.
constexpr int kDieRangeMin = -10;

/// Highest die temperature the sensor range must cover, in degrees Celsius:
/// above the hot stop of temperature_constants.hpp with margin.
constexpr int kDieRangeMax = 80;

/// The first ESP-IDF whose driver applies the die calibration of the
/// ESP32-S31 (v6.1.1, commit 5e4376289c): the read of our own must go then.
constexpr int kIdfCalibratesMajor = 6;

/// Minor version of the first ESP-IDF that calibrates the die sensor.
constexpr int kIdfCalibratesMinor = 1;

/// Patch version of the first ESP-IDF that calibrates the die sensor.
constexpr int kIdfCalibratesPatch = 1;

}  // namespace power_shell
