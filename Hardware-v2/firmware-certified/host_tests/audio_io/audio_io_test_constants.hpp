// uses-cert: stamp-file GOLD 5088-18F1-F212-8D33
/// @file
/// Values that the audio_io tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace aio_test {

/// Sample rate that the board codec sets.
constexpr core::Frequency<core::Hz> kExpectedRate{48000};
/// Compact disc sample rate, which the board does not run at.
constexpr core::Frequency<core::Hz> kCdRate{44100};
/// Read and write timeout that the tests expect.
constexpr core::Delay<core::ms> kExpectedTimeout{100};

/// Samples in the buffers that the transfer tests pass.
constexpr std::size_t kBufferSamples = 8;
/// Samples that the fake driver reports as moved.
constexpr std::size_t kMovedSamples = 6;

}  // namespace aio_test
