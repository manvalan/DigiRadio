// uses-cert: stamp-file GOLD 7CEE-1FF1-F26C-DEDE
/// @file
/// Values of the source selection.
#pragma once

#include <cstdint>

namespace svc {

/// Time the output is left to settle after the mute and before the route
/// changes, in ms: the slew of the DSP program v5. To be confirmed by ear.
constexpr std::uint32_t kSourceMuteSettleMs = 20;

}  // namespace svc
