// uses-cert: stamp-file GOLD C344-F3F1-99D2-5BF0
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

/// L3: the DSP tone heard by the ESP32. Needs the ESP32 I2S option.
[[nodiscard]] LineResult runDspToEsp32Line(const AudioTestPorts& ports);

/// L4: a tone of the ESP32 at the DSP input. Needs the ESP32 I2S option.
[[nodiscard]] LineResult runEsp32ToDspLine(const AudioTestPorts& ports);

/// L5: the S/PDIF transmitter registers, read only.
[[nodiscard]] LineResult runToslinkLine(const AudioTestPorts& ports);

}  // namespace atest
