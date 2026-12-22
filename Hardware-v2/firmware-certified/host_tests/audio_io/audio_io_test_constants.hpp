// uses-cert: stamp-file GOLD 06C7-D500-9C85-8049
/// @file
/// Values that the audio_io tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>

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

/// DMA descriptors that ESP-IDF 6.1.1 uses by default.
constexpr std::uint32_t kIdfDmaDescriptors = 6;
/// Frames of each descriptor that ESP-IDF 6.1.1 uses by default.
constexpr aio::FrameCount kIdfDmaFrames{240};

/// How long a transfer may take to answer before it counts as queued.
constexpr std::chrono::milliseconds kAnswerWait{20};
/// Rounds of each thread in the race test.
constexpr int kRaceRounds = 1000;

}  // namespace aio_test
