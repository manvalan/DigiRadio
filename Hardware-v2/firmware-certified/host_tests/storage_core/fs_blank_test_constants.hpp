// uses-cert: stamp-file GOLD 7716-3F6B-561C-5F93
/// @file
/// Offsets of the blank sample tests. Values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace storage_test {

/// Reads of a blank part: 64 spaced sectors and the second superblock.
inline constexpr std::size_t kBlankReads = 65;
/// Start of the second superblock block.
inline constexpr std::uint32_t kSecondBlock = 4096;
/// Start of the second spaced sample.
inline constexpr std::uint32_t kSecondSample = 262144;
/// Start of the last spaced sample.
inline constexpr std::uint32_t kLastSample = 16515072;
/// Last byte of the last sampled zone.
inline constexpr std::uint32_t kLastSampledByte = kLastSample + 255;

}  // namespace storage_test
