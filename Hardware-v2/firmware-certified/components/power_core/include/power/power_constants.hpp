// uses-cert: stamp-file GOLD A165-EE5B-1A49-376A
/// @file
/// Times of the power chapter. This file holds values only, so that every
/// number has one name.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace power {

/// Milliseconds PWR_ALERT must stay low before the alert counts.
constexpr std::uint32_t kAlertDebounceMs = 20;

/// Milliseconds between two readings of the charger and the gauge.
constexpr std::uint32_t kPowerPollMs = 1000;

/// Time between the end of the boot and the first automatic
/// power-on of the analog domain.
constexpr core::Delay<core::ms> kAnalogAutoDelay{10000};

}  // namespace power
