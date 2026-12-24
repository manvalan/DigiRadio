// uses-cert: stamp-file GOLD C652-BBA3-58DF-5D76
/// @file
/// Values that the CRC and image verifier tests use.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace storage_test {

/// The bytes "123456789", the usual CRC check input.
constexpr std::array<std::uint8_t, 9> kCrcCheckInput{
    '1', '2', '3', '4', '5', '6', '7', '8', '9'};
/// Its CRC-32/IEEE.
constexpr std::uint32_t kCrcCheckValue = 0xCBF43926;
/// Where the incremental test splits the input.
constexpr std::size_t kCrcSplit = 4;

/// An image of three whole chunks and a part of a fourth.
constexpr std::size_t kImageBytes = 1000;
/// An image of exactly two chunks.
constexpr std::size_t kWholeChunksBytes = 512;
/// An offset in the second chunk.
constexpr std::uint32_t kMiddleOffset = 300;
/// Step of the image pattern, so that no two chunks are alike.
constexpr std::size_t kPatternStep = 7;

}  // namespace storage_test
