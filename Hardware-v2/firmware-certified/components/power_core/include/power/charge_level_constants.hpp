// uses-cert: stamp-file GOLD DD0D-07EE-7339-0398
/// @file
/// Where the charge stops and starts again, as Michele decided on 24/12: the
/// cell is kept below full to last longer. The BQ25896 knows only the
/// voltage, so the firmware holds the charge by the charge of the gauge.
/// Values only.
#pragma once

#include "core/quantity.hpp"

namespace power {

/// Charge at or above which the charge is held.
constexpr core::Ratio<core::percent> kChargeStopCharge{95};

/// Charge below which a held charge starts again.
constexpr core::Ratio<core::percent> kChargeResumeCharge{90};

/// Shortest time between two changes of the level hold, so that a gauge
/// read that comes and goes never beats CHG_CONFIG.
constexpr core::Delay<core::ms> kChargeLevelSettle{60000};

static_assert(kChargeResumeCharge < kChargeStopCharge);

}  // namespace power
