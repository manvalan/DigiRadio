// uses-cert: stamp-file GOLD AEE5-70DF-E596-E59A
/// @file
/// The words program v6 ships in a unity and in a closed gain or mute cell,
/// to check its image against. Values only: no function lives here.
#pragma once

#include <cstdint>

#include "dsp/audio_constants.hpp"

namespace dsp::mixer {

/// 1.0 in 8.24: a gain at 0 dB, or a mute that passes.
constexpr std::int32_t kShippedUnityWord = kMuteOpen;

/// A gain at -80 dB: a closed input.
constexpr std::int32_t kShippedClosedWord = 0x68E;

}  // namespace dsp::mixer
