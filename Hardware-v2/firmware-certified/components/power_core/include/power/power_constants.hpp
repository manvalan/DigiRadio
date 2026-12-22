// uses-cert: stamp-file GOLD 6469-EB62-28EB-CFF2
/// @file
/// Times of the power chapter. This file holds values only, so that every
/// number has one name.
#pragma once

#include <cstdint>
#include <limits>

#include "core/quantity.hpp"

namespace power {

/// Time PWR_ALERT must stay low before the alert counts.
constexpr core::Delay<core::ms> kAlertDebounce{20};

/// Time between two readings of the charger and the gauge.
constexpr core::Delay<core::ms> kPowerPoll{1000};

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
