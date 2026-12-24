// uses-cert: stamp-file GOLD 908A-7521-CC3D-CDD1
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

/// Instant of a change of the speaker, in ms.
constexpr std::int64_t kSpeakerSinceMs = 123456;

}  // namespace boot_test
