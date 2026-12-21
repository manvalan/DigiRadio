// uses-cert: stamp-file GOLD EF29-9254-294E-4BE0
/// @file
/// Times of the power chapter. This file holds values only, so that every
/// number has one name.
#pragma once

#include <cstdint>
#include <limits>

#include "core/quantity.hpp"

namespace power {

/// Milliseconds PWR_ALERT must stay low before the alert counts.
constexpr std::uint32_t kAlertDebounceMs = 20;

/// Milliseconds between two readings of the charger and the gauge.
constexpr std::uint32_t kPowerPollMs = 1000;

/// Time between the end of the boot and the first automatic
/// power-on of the analog domain.
constexpr core::Delay<core::ms> kAnalogAutoDelay{10000};

/// Milliseconds a clock reading may be older than the mark it is compared
/// with and still be recognised as older.
constexpr std::uint32_t kStaleReadingMs = 60000;

/// Longest elapsed time believed; a longer one is a reading older than the
/// mark, seen through the wrap of the clock.
constexpr std::uint32_t kMaxElapsedMs =
    std::numeric_limits<std::uint32_t>::max() - kStaleReadingMs;

}  // namespace power
