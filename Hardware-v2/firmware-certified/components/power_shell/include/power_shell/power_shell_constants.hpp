// uses-cert: stamp-file GOLD F796-F540-FE20-027C
/// @file
/// Names and values of what the power chapter stores in NVS. Values only.
#pragma once

#include <cstddef>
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

/// Key of the reason of the return from a sleep, in the platform namespace.
constexpr char kSleepReturnKey[] = "sleep_return";

/// Bytes of the reason: the magic in four little-endian bytes, then the
/// number of the reason.
constexpr std::size_t kSleepReturnBytes =
    sizeof(std::uint32_t) + sizeof(std::uint8_t);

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

}  // namespace power_shell
