// uses-cert: stamp-file GOLD 83DD-7D6F-6993-8228
/// @file
/// The test of each line. Each leaves its own source stopped; the output
/// mute, test signal and volume are put back by the runner.
#pragma once

#include "atest/ports.hpp"
#include "atest/report.hpp"

namespace atest {

/// L1: the tone of the tuner at the DSP input, the Bluetooth output muted.
[[nodiscard]] LineResult runRadioLine(const AudioTestPorts& ports);

}  // namespace atest
