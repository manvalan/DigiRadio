// uses-cert: stamp-file GOLD 6F22-38C5-3483-DC62
/// @file
/// Values of the sleep timer.
#pragma once

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"
#include "svc/minute_unit.hpp"

namespace svc {

/// Shortest and longest sleep.
inline constexpr core::Delay<minute> kMinSleep{1};
inline constexpr core::Delay<minute> kMaxSleep{120};

/// Length of the fade out at the end of the sleep.
inline constexpr core::Delay<core::ms> kSleepFadeOut{30000};

/// Where the fade out ends: the quietest volume the radio has.
inline constexpr core::VolumeLevel kSleepSilence =
    core::VolumeLevel::fixed(core::VolumeRange::kMin);

}  // namespace svc
