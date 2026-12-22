// uses-cert: stamp-file GOLD E077-6CF2-705D-9DD5
/// @file
/// The commands that change the signal paths and outputs of the program.
#pragma once

#include <variant>

#include "dsp/sound_modes.hpp"
#include "dsp/sound_values.hpp"

namespace dsp {

/// Mute or let through the Bluetooth output.
// uses-cert: stamp GOLD 15E7-192A-AC90-0226
struct SetOutputMute {
    /// Wanted state.
    MuteState state;
};

/// Set the level trim of one input.
// uses-cert: stamp GOLD C15F-8242-B350-152F
struct SetSourceTrim {
    /// Input to trim.
    TrimInput input;
    /// Its trim.
    TrimGain gain;
};

/// Lower the programme under the beep, or put it back.
// uses-cert: stamp GOLD F8DE-48EB-C260-2E53
struct SetDucking {
    /// Lowered or not.
    DuckState state;
    /// How far, while lowered.
    DuckDepth depth;
};

/// Play the programme or a test signal.
// uses-cert: stamp GOLD B747-B601-B13D-F0E8
struct SelectTestSignal {
    /// Wanted signal.
    TestSignal signal;
};

/// Set the delay of the TOSLINK output.
// uses-cert: stamp GOLD 98A6-FFCE-F580-559D
struct SetToslinkDelay {
    /// Wanted delay.
    ToslinkDelay delay;
};

/// One change of the paths.
using PathCommand = std::variant<SetOutputMute, SetSourceTrim, SetDucking,
    SelectTestSignal, SetToslinkDelay>;

}  // namespace dsp
