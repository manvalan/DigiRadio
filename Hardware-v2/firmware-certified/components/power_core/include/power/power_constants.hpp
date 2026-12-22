// uses-cert: stamp-file GOLD 017A-9270-A078-61A7
/// @file
/// Times of the power chapter. This file holds values only, so that every
/// number has one name.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace power {

/// Time PWR_ALERT must stay low before the alert counts.
constexpr core::Delay<core::ms> kAlertDebounce{20};

/// Time between two readings of the charger and the gauge.
constexpr core::Delay<core::ms> kPowerPoll{1000};

/// Time between the end of the boot and the first automatic
/// power-on of the analog domain.
constexpr core::Delay<core::ms> kAnalogAutoDelay{10000};

}  // namespace power
