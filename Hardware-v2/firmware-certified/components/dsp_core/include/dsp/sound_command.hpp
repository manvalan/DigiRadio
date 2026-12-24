// uses-cert: stamp-file GOLD C91D-C983-F3C2-FC34
/// @file
/// The commands that change the sound of the running program.
#pragma once

#include <variant>

#include "dsp/enhance_level.hpp"
#include "dsp/sound_modes.hpp"
#include "dsp/sound_values.hpp"

namespace dsp {

/// Turn the loudness correction on or off.
// uses-cert: stamp GOLD EE32-5572-3ECF-49DA
struct SetLoudness {
    /// Wanted mode.
    LoudnessMode mode;
};

/// Set the bass enhancer.
// uses-cert: stamp GOLD A0D2-E4B3-4DF7-D93D
struct SetBassEnhancer {
    /// In or out.
    BassEnhancerMode mode;
    /// Strength while in.
    BassIntensity intensity;
};

/// Set the depth of the bass boost.
// uses-cert: stamp GOLD 16AC-82BB-4D4E-E0E1
struct SetBassBoost {
    /// Wanted level.
    EnhanceLevel level;
};

/// Set the depth of the stereo spread.
// uses-cert: stamp GOLD 170E-CD23-9949-4407
struct SetSpread {
    /// Wanted level.
    EnhanceLevel level;
};

/// Balance, width and mono of the output matrix.
// uses-cert: stamp GOLD 01D2-11CB-0527-6A33
struct MatrixSetting {
    /// Side the sound leans to.
    Balance balance;
    /// Width, ignored in mono.
    StereoWidth width;
    /// Sum of the channels on both outputs.
    MonoMode mono;
};

/// Set the output matrix.
// uses-cert: stamp GOLD 117F-F66A-62C9-5FAD
struct SetMatrix {
    /// Wanted matrix.
    MatrixSetting matrix;
};

/// Load the compressor curves.
// uses-cert: stamp GOLD A5A6-65A1-23AE-EC51
struct LoadCompressor {
    /// Wanted curve.
    CompressorProfile profile;
};

/// One change of the sound.
using SoundCommand = std::variant<SetLoudness, SetBassEnhancer, SetBassBoost,
    SetSpread, SetMatrix, LoadCompressor>;

}  // namespace dsp
