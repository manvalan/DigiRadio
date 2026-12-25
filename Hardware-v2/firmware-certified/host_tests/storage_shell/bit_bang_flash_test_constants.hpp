// uses-cert: stamp-file GOLD 7AD4-453C-BE90-929C
/// @file
/// Values of the tests of the hand-driven transport of U3. This file holds
/// values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

/// A page of the tests.
inline constexpr std::int64_t kTestPage = 8192;
/// The sector that holds it.
inline constexpr std::int64_t kTestSector = 8192;
/// The byte the tests write.
inline constexpr std::uint8_t kTestByte = 0x3C;
/// Bytes of a read that spans more than one frame.
inline constexpr std::size_t kLongRead = 10000;
/// Frames of kReadChunkBytes that the long read takes.
inline constexpr int kLongReadFrames = 3;
/// Status reads that show U3 busy.
inline constexpr int kBusyReads = 3;
/// Milliseconds the fake clock moves on every yield.
inline constexpr std::int64_t kYieldStepMs = 5;
/// Bytes of a page that reach U3 before the power fails.
inline constexpr int kHalfPage = 128;
/// Bytes of a sector that are erased before the power fails.
inline constexpr int kHalfSector = 2048;

/// The longest wait for the pads that the plan of the filesystem gives
/// (filesystem.md): kPadLeaseWait must stay at it.
inline constexpr core::Delay<core::ms> kPlannedPadLeaseWait{1000};
/// What a give-up may come after the end of its wait, on a busy host.
inline constexpr core::Delay<core::ms> kPadGiveUpSlack{300};

}  // namespace storage_test
