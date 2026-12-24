// uses-cert: stamp-file GOLD 5C9D-1EC1-1021-F4CA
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

/// Lowest charge a charge can end at and be taken as full.
constexpr core::Ratio<core::percent> kFullMarkLowest{80};

/// Highest charge a charge can end at and be taken as full.
constexpr core::Ratio<core::percent> kFullMarkHighest{95};

static_assert(kChargeResumeCharge < kChargeStopCharge);
static_assert(kFullMarkLowest < kFullMarkHighest);

}  // namespace power
