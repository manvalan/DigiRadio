// uses-cert: stamp-file GOLD 1A23-6D0E-2AEE-0CF7
/// @file
/// Values that the audio_io tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstdint>

namespace aio_test {

/// Sample rate, in hertz, that the board codec sets.
constexpr std::uint32_t kExpectedRateHz = 48000;
/// Compact disc sample rate, which the board does not run at.
constexpr std::uint32_t kCdRateHz = 44100;
/// Slot width, in bits, that the tests expect.
constexpr std::uint32_t kExpectedSlotBits = 32;
/// Read and write timeout, in milliseconds, that the tests expect.
constexpr std::uint32_t kExpectedTimeoutMs = 100;

}  // namespace aio_test
