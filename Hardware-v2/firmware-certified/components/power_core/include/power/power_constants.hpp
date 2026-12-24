// uses-cert: stamp-file GOLD 5329-C301-0BAD-80B8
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

/// Time the charge stays off after a fault has cleared
/// (gestione-alimentazione.md, section 3, level 3).
constexpr core::Delay<core::ms> kFaultCooling{60000};

/// Time between two new start-ups of a charger whose start-up failed
/// (batteria/02-analisi-piano.md, 2.a).
constexpr core::Delay<core::ms> kSafetyRetry{60000};

}  // namespace power
