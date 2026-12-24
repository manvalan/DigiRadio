// uses-cert: stamp-file GOLD 4F66-9609-7591-9B91
/// @file
/// Numbers of the tests of the diag check of the Bluetooth module.
#pragma once

#include <cstdint>

namespace composition_test {

/// The rate of the DSP, in Hz, and another one.
constexpr std::uint32_t kDspI2sRate = 48000;
constexpr std::uint32_t kWrongI2sRate = 44100;

}  // namespace composition_test
