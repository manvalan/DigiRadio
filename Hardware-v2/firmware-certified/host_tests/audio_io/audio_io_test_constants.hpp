// uses-cert: stamp-file GOLD 912C-F132-18D5-6252
/// @file
/// Values that the audio_io tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstddef>

#include "aio/pcm_frame.hpp"
#include "core/quantity.hpp"

namespace aio_test {

/// Sample rate that the board codec sets.
constexpr core::Frequency<core::Hz> kExpectedRate{48000};
/// Compact disc sample rate, which the board does not run at.
constexpr core::Frequency<core::Hz> kCdRate{44100};
/// Read and write timeout that the tests expect.
constexpr core::Delay<core::ms> kExpectedTimeout{100};

/// Frames in the buffers that the transfer tests pass.
constexpr std::size_t kBufferFrames = 8;
/// Frames that the fake driver reports as moved.
constexpr aio::FrameCount kMovedFrames{6};

}  // namespace aio_test
