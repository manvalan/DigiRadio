// uses-cert: stamp-file GOLD CCBE-C7A9-1240-398D
/// @file
/// Values of the tests of the hand-driven transport of U3. This file holds
/// values only.
#pragma once

#include <cstdint>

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

}  // namespace storage_test
