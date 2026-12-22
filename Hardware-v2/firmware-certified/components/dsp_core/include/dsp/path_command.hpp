// uses-cert: stamp-file GOLD C534-A7DC-8426-651D
/// @file
/// The commands that change the signal paths and outputs of the program.
#pragma once

#include <variant>

#include "dsp/sound_modes.hpp"

namespace dsp {

/// Mute or let through the Bluetooth output.
// uses-cert: stamp GOLD 15E7-192A-AC90-0226
struct SetOutputMute {
    /// Wanted state.
    MuteState state;
};

/// One change of the paths.
using PathCommand = std::variant<SetOutputMute>;

}  // namespace dsp
