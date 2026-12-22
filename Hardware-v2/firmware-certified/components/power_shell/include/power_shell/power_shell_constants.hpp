// uses-cert: stamp-file GOLD E1F9-288B-0F83-DFC1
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

}  // namespace power_shell
