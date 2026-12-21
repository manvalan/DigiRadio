// uses-cert: stamp-file GOLD 1600-463A-9FF3-2CD5
/// @file
/// Times of the power chapter. This file holds values only, so that every
/// number has one name.
#pragma once

#include <cstdint>

namespace power {

/// Milliseconds PWR_ALERT must stay low before the alert counts.
constexpr std::uint32_t kAlertDebounceMs = 20;

/// Milliseconds between two readings of the charger and the gauge.
constexpr std::uint32_t kPowerPollMs = 1000;

}  // namespace power
