// uses-cert: stamp-file GOLD 7AC5-9F3C-0B1F-9CA7
/// @file
/// Values of the sleep timer.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "svc/minute_unit.hpp"

namespace svc {

/// Shortest and longest sleep.
inline constexpr core::Delay<minute> kMinSleep{1};
inline constexpr core::Delay<minute> kMaxSleep{120};

/// Length of the fade out at the end of the sleep.
inline constexpr core::Delay<core::ms> kSleepFadeOut{30000};

/// Attenuation the fade out goes down to, from 0 dB.
inline constexpr core::Level<core::dB> kSleepFadeOutFloor{-45};

}  // namespace svc
