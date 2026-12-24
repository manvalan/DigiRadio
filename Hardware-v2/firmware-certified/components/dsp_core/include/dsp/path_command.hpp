// uses-cert: stamp-file GOLD 501D-B322-247B-876E
/// @file
/// The commands that change the signal paths and outputs of the program.
#pragma once

#include <variant>

#include "dsp/sound_modes.hpp"
#include "dsp/sound_values.hpp"

namespace dsp {

/// Mute or let through the Bluetooth output.
// uses-cert: stamp GOLD 8C57-E372-4486-04F4
struct SetOutputMute {
    /// Wanted state.
    MuteState state;
};

/// Set the level trim of one input.
// uses-cert: stamp GOLD 7DA9-9C66-39FE-8A1A
struct SetSourceTrim {
    /// Input to trim.
    TrimInput input;
    /// Its trim.
    TrimGain gain;
};

/// Lower the programme under the beep, or put it back.
// uses-cert: stamp GOLD E26B-5661-DDFE-37C7
struct SetDucking {
    /// Lowered or not.
    DuckState state;
    /// How far, while lowered.
    DuckDepth depth;
};

/// Play the programme or a test signal.
// uses-cert: stamp GOLD 3149-7690-2971-8522
struct SelectTestSignal {
    /// Wanted signal.
    TestSignal signal;
};

/// Set the delay of the TOSLINK output.
// uses-cert: stamp GOLD DFD1-67E5-F63E-618D
struct SetToslinkDelay {
    /// Wanted delay.
    ToslinkDelay delay;
};

/// One change of the paths.
using PathCommand = std::variant<SetOutputMute, SetSourceTrim, SetDucking,
    SelectTestSignal, SetToslinkDelay>;

}  // namespace dsp
