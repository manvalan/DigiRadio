// uses-cert: stamp-file GOLD 09E8-753D-4289-E9EE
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

}  // namespace power_shell
