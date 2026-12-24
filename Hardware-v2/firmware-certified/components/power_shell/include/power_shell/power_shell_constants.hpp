// uses-cert: stamp-file GOLD CF89-4AAC-5509-FB43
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

/// Stored value of a fitted battery.
constexpr std::uint8_t kStoredBatteryFitted = 1;

/// Stored value of no battery.
constexpr std::uint8_t kStoredNoBattery = 0;

/// NVS key of the cause of the last shutdown, an unsigned 8-bit value.
constexpr char kShutdownCauseKey[] = "shutdown_why";

/// Stored value of no shutdown.
constexpr std::uint8_t kStoredNoShutdown = 0;

/// Stored value of a shutdown on a critical battery.
constexpr std::uint8_t kStoredBatteryShutdown = 1;

/// Stored value of a shutdown by the storage command.
constexpr std::uint8_t kStoredStorageShutdown = 2;

/// Lowest die temperature the sensor range must cover, in degrees Celsius:
/// below the cold stop of temperature_constants.hpp with margin.
constexpr int kDieRangeMin = -10;

/// Highest die temperature the sensor range must cover, in degrees Celsius:
/// above the hot stop of temperature_constants.hpp with margin.
constexpr int kDieRangeMax = 80;

}  // namespace power_shell
