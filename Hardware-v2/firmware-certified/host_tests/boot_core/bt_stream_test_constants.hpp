// uses-cert: stamp-file GOLD D6C4-54B0-C71B-5D81
/// @file
/// Numbers of the tests of the stream members of the "bt" card.
#pragma once

#include <cstdint>

namespace boot_test {

/// Rates of the stream the tests tell, in Hz.
constexpr std::uint32_t kI2sRate = 48000;
constexpr std::uint32_t kA2dpRate = 44100;

}  // namespace boot_test
