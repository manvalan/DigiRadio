// uses-cert: stamp-file GOLD 8AC5-C601-D597-1DD8
/// @file
/// The commands that change the sound of the running program.
#pragma once

#include <variant>

#include "dsp/sound_modes.hpp"

namespace dsp {

/// Turn the loudness correction on or off.
// uses-cert: stamp GOLD EF70-A5F9-BEEB-BBF4
struct SetLoudness {
    /// Wanted mode.
    LoudnessMode mode;
};

/// One change of the sound.
using SoundCommand = std::variant<SetLoudness>;

}  // namespace dsp
