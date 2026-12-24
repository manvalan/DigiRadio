// uses-cert: stamp-file GOLD 0206-2736-8391-C63E
/// @file
/// Sizes of the files and volumes of the file store tests. Values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

/// Room of the test volume.
inline constexpr core::Size<core::bytes> kVolumeTotal{16777216};
/// Used bytes of a volume with room to spare.
inline constexpr core::Size<core::bytes> kVolumeUsed{8192};
/// A volume with 199 bytes free.
inline constexpr core::Size<core::bytes> kVolumeNearlyFull{16777017};
/// A file that needs 200 bytes free to be replaced.
inline constexpr std::size_t kSmallFile = 100;
/// A file that spans more than one comparison block.
inline constexpr std::size_t kTwoBlockFile = 6000;
/// Largest file the store takes.
inline constexpr std::size_t kLargestFile = 65536;
/// Files the store keeps.
inline constexpr std::size_t kMostFiles = 16;
/// Longest name.
inline constexpr std::size_t kLongestName = 31;
/// Fill of the test files.
inline constexpr std::uint8_t kFill = 0x5A;

}  // namespace storage_test
