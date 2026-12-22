// uses-cert: stamp-file GOLD 3530-19A5-0B8E-6E49
/// @file
/// What was last asked of the outputs, which the chip does not report.
#pragma once

#include "dsp/sound_modes.hpp"

namespace dsp {

/// The output mute and the test signal. The defaults are those of a program
/// just downloaded.
// uses-cert: stamp GOLD FC34-C961-784E-9587
struct PathState {
    /// Bluetooth output.
    MuteState output = MuteState::Passing;
    /// What the outputs play.
    TestSignal signal = TestSignal::Programme;
};

}  // namespace dsp
