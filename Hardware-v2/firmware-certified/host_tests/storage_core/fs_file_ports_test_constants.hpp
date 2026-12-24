// uses-cert: stamp-file GOLD A455-B2C1-1521-9B6A
/// @file
/// Values of the tests of the file ports. This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

/// A file larger than two blocks of any size the tests use, and not a
/// multiple of either.
inline constexpr std::size_t kStreamBytes = 9001;
/// Small blocks, as a slow sender gives them.
inline constexpr std::size_t kSmallBlock = 512;
/// Large blocks, as one sector.
inline constexpr std::size_t kLargeBlock = 4096;
/// A byte the read-back gets wrong.
inline constexpr std::uint8_t kWrongByte = 0x5A;
/// A volume with almost no room left.
inline constexpr core::Size<core::bytes> kTinyTotal{8192};
/// Bytes taken on that volume.
inline constexpr core::Size<core::bytes> kTinyUsed{4096};

}  // namespace storage_test
