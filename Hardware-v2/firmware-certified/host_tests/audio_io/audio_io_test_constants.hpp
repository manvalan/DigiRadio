// uses-cert: stamp-file GOLD 91A4-3F4A-EA4F-FAAF
/// @file
/// Values that the audio_io tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstddef>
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

/// Samples in the buffers that the transfer tests pass.
constexpr std::size_t kBufferSamples = 8;
/// Samples that the fake driver reports as moved.
constexpr std::size_t kMovedSamples = 6;

}  // namespace aio_test
