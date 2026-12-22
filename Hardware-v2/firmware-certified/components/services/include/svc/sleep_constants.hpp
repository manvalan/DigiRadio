// uses-cert: stamp-file GOLD CC8B-DE81-9347-D5C3
/// @file
/// Values of the sleep timer.
#pragma once

#include <array>
#include <string_view>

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

/// Period the services tick the sleep at.
inline constexpr core::Delay<core::ms> kSleepTickPeriod{200};

/// Words of svc::SleepPhase, indexed by its value.
inline constexpr auto kSleepPhaseTokens = std::to_array<std::string_view>(
    {"idle", "running", "fading", "silencing", "standby", "resuming"});

}  // namespace svc
