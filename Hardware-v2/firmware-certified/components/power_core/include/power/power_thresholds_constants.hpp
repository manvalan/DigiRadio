// uses-cert: stamp-file GOLD EE36-CBEB-CDED-791D
/// @file
/// Thresholds of the low battery (gestione-alimentazione.md, Parte 3a).
/// All are provisional: the datasheet of the cell and of its protection has
/// not been read yet. Values only, so that every number has one name.
#pragma once

#include "core/quantity.hpp"

namespace power {

/// Charge at or below which the battery is low.
constexpr core::Ratio<core::percent> kWarnCharge{10};

/// Voltage under which the battery is low.
constexpr core::Voltage<core::mV> kWarnCell{3400};

/// Charge at or below which the battery is critical.
constexpr core::Ratio<core::percent> kCutCharge{3};

/// Voltage under which the battery is critical.
constexpr core::Voltage<core::mV> kCutCell{3300};

/// Charge above which the warning clears, with kClearCell (provisional).
constexpr core::Ratio<core::percent> kClearCharge{12};

/// Voltage from which the warning clears, with kClearCharge (provisional).
constexpr core::Voltage<core::mV> kClearCell{3450};

/// Time a threshold must be crossed without a break before it counts.
constexpr core::Delay<core::ms> kBatteryHold{30000};

static_assert(kCutCharge < kWarnCharge && kWarnCharge < kClearCharge);
static_assert(kCutCell < kWarnCell && kWarnCell < kClearCell);

}  // namespace power
