// uses-cert: stamp-file GOLD F591-E4BE-40A0-8A1E
/// @file
/// Regions and sizes of the volume tests. Values only.
#pragma once

#include <cstddef>

#include "core/flash_region.hpp"
#include "storage/fs_region.hpp"

namespace storage_test {

/// Blocks that a format of all of U3 erases.
inline constexpr std::size_t kBlocksOfU3 = 256;
/// Erased blocks after which the update of a test starts.
inline constexpr std::size_t kBlocksBeforeUpdate = 3;
/// A partition that ends one block past the region of U3.
inline constexpr core::FlashRegion kPastU3 =
    core::FlashRegion::make(
        storage::kU3FsRegion.start(),
        storage::kU3FsRegion.length() + core::Size<core::bytes>{65536})
        .value();
/// Room that the fake library reports.
inline constexpr core::Size<core::bytes> kTotalBytes{16777216};
/// Bytes that the fake library reports as taken.
inline constexpr core::Size<core::bytes> kUsedBytes{8192};

}  // namespace storage_test
