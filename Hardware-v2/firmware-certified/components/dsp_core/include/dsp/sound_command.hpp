// uses-cert: stamp-file GOLD 2551-58A8-288D-785E
/// @file
/// The commands that change the sound of the running program.
#pragma once

#include <variant>

#include "dsp/enhance_level.hpp"
#include "dsp/sound_modes.hpp"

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

/// One change of the sound.
using SoundCommand =
    std::variant<SetLoudness, SetBassEnhancer, SetBassBoost, SetSpread>;

}  // namespace dsp
