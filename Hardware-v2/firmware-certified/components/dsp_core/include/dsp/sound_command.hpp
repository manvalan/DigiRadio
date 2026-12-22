// uses-cert: stamp-file GOLD 5023-4528-8A40-4577
/// @file
/// The commands that change the sound of the running program.
#pragma once

#include <variant>

#include "dsp/enhance_level.hpp"
#include "dsp/sound_modes.hpp"
#include "dsp/sound_values.hpp"

namespace dsp {

/// Turn the loudness correction on or off.
// uses-cert: stamp GOLD EF70-A5F9-BEEB-BBF4
struct SetLoudness {
    /// Wanted mode.
    LoudnessMode mode;
};

/// Set the bass enhancer.
// uses-cert: stamp GOLD 4348-860C-B1AB-ACE3
struct SetBassEnhancer {
    /// In or out.
    BassEnhancerMode mode;
    /// Strength while in.
    BassIntensity intensity;
};

/// Set the depth of the bass boost.
// uses-cert: stamp GOLD 3E91-47FA-9F7A-0DDE
struct SetBassBoost {
    /// Wanted level.
    EnhanceLevel level;
};

/// Set the depth of the stereo spread.
// uses-cert: stamp GOLD 0280-5911-57E9-4FB6
struct SetSpread {
    /// Wanted level.
    EnhanceLevel level;
};

/// Balance, width and mono of the output matrix.
// uses-cert: stamp GOLD EE7A-AB2A-1776-7033
struct MatrixSetting {
    /// Side the sound leans to.
    Balance balance;
    /// Width, ignored in mono.
    StereoWidth width;
    /// Sum of the channels on both outputs.
    MonoMode mono;
};

/// Set the output matrix.
// uses-cert: stamp GOLD EE6E-6133-D9FF-9B76
struct SetMatrix {
    /// Wanted matrix.
    MatrixSetting matrix;
};

/// Load the compressor curves.
// uses-cert: stamp GOLD 8773-0EE4-6FF6-7B92
struct LoadCompressor {
    /// Wanted curve.
    CompressorProfile profile;
};

/// One change of the sound.
using SoundCommand = std::variant<SetLoudness, SetBassEnhancer, SetBassBoost,
    SetSpread, SetMatrix, LoadCompressor>;

}  // namespace dsp
