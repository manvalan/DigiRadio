// uses-cert: stamp-file GOLD A923-97E5-F1CA-246F
/// @file
/// Numbers of the tests of the stream members of the "bt" card.
#pragma once

#include <cstdint>

namespace boot_test {

/// Rates of the stream the tests tell, in Hz.
constexpr std::uint32_t kI2sRate = 48000;
constexpr std::uint32_t kA2dpRate = 44100;

/// Lines dropped as not valid.
constexpr std::uint16_t kDiscardedLines = 7;

}  // namespace boot_test
