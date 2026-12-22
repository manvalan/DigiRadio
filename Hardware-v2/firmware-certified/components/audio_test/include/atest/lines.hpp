// uses-cert: stamp-file GOLD A537-785A-3D87-B1CA
/// @file
/// The test of each line. Each leaves its own source stopped; the output
/// mute, test signal and volume are put back by the runner.
#pragma once

#include "atest/ports.hpp"
#include "atest/report.hpp"

namespace atest {

/// L1: the tone of the tuner at the DSP input, the Bluetooth output muted.
[[nodiscard]] LineResult runRadioLine(const AudioTestPorts& ports);

/// L2: the DSP tone to the speaker, at kTestVolume, and the A2DP state.
[[nodiscard]] LineResult runDspToBtLine(const AudioTestPorts& ports);

}  // namespace atest
