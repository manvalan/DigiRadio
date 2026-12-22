// uses-cert: stamp-file GOLD 0C29-0ED4-4E47-E9FC
/// @file
/// Two-state and few-state choices of the sound and path commands.
#pragma once

#include <cstdint>

namespace dsp {

/// Loudness correction of the Bluetooth output.
enum class LoudnessMode : std::uint8_t { Off, On };

/// A signal let through or silenced.
enum class MuteState : std::uint8_t { Passing, Muted };

/// The bass enhancer in or out of the signal.
enum class BassEnhancerMode : std::uint8_t { Off, On };

}  // namespace dsp
