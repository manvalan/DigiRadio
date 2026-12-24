// uses-cert: stamp-file GOLD 12D3-C351-CEE4-D449
/// @file
/// Level of the volume during the fade out of a sleep.
#pragma once

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"
#include "svc/sleep_constants.hpp"

namespace svc {

/// How far the fade out is, from its start to silence.
using FadeProgress =
    core::Bounded<core::Ratio<core::percent>, core::PercentRange>;

/// The volume that far from the chosen one towards kSleepSilence, linear in
/// dB.
[[nodiscard]] core::VolumeLevel fadedVolume(core::VolumeLevel user,
                                            FadeProgress progress) noexcept;

}  // namespace svc
