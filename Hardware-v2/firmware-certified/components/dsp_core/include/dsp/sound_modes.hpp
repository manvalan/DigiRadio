// uses-cert: stamp-file GOLD D31C-DAFD-ED75-68C3
/// @file
/// Two-state and few-state choices of the sound and path commands.
#pragma once

#include <cstdint>

namespace dsp {

/// Loudness correction of the Bluetooth output.
enum class LoudnessMode : std::uint8_t { Off, On };

/// A signal let through or silenced.
enum class MuteState : std::uint8_t { Passing, Muted };

}  // namespace dsp
