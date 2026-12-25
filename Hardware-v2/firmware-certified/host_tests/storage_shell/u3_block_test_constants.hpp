// uses-cert: stamp-file GOLD 10AF-ABF5-272A-98B9
/// @file
/// Values of the tests of the block device of U3. This file holds values
/// only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace storage_test {

/// A page boundary of the block device.
inline constexpr std::uint64_t kBlockPage = 4096;
/// An address that is not on a page boundary.
inline constexpr std::uint64_t kBlockOdd = 4100;
/// Pages that one write of the tests spans.
inline constexpr std::size_t kWritePages = 3;
/// Sectors that one erase of the tests spans.
inline constexpr std::size_t kEraseSectors = 16;
/// The byte the tests write.
inline constexpr std::uint8_t kBlockByte = 0xA5;

}  // namespace storage_test
