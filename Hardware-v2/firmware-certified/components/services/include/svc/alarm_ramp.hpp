// uses-cert: stamp-file GOLD A8DC-B907-9D96-2C5B
/// @file
/// Volume of the wake-up fade-in.
#pragma once

#include "core/unit_ranges.hpp"
#include "core/units.hpp"
#include "svc/alarm_types.hpp"

namespace svc {

/// The volume after elapsed time of a fade-in: linear from kAlarmRampStart
/// to the target, never above it, rounded down to whole dB (the audio
/// controls step in dB). The target at once when the fade is 0 or the
/// target is not above the start.
[[nodiscard]] core::VolumeLevel rampLevel(core::VolumeLevel target,
                                          core::Delay<core::ms> elapsed,
                                          FadeIn fade) noexcept;

}  // namespace svc
