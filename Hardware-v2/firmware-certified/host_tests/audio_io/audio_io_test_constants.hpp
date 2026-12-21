// uses-cert: stamp-file GOLD 9389-545E-F70E-E3A7
/// @file
/// Values that the audio_io tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstdint>

namespace aio_test {

/// Sample rate, in hertz, that the board codec sets.
constexpr std::uint32_t kExpectedRateHz = 48000;
/// Slot width, in bits, that the tests expect.
constexpr std::uint32_t kExpectedSlotBits = 32;
/// Read and write timeout, in milliseconds, that the tests expect.
constexpr std::uint32_t kExpectedTimeoutMs = 100;

}  // namespace aio_test
