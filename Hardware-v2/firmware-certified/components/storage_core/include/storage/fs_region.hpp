// uses-cert: stamp-file GOLD 543F-A431-081A-E19F
/// @file
/// The one region the filesystem writes: the whole of U3. It is an address
/// range of U3, not of the flash of the chip. This file holds values only.
#pragma once

#include <cstddef>

#include "core/flash_region.hpp"
#include "storage/flash_ids.hpp"
#include "storage/write_plan_constants.hpp"

namespace storage {

/// Name under which the region is registered and mounted.
inline constexpr char kFsPartitionLabel[] = "storage";

/// Longest partition label of ESP-IDF.
inline constexpr std::size_t kMaxPartitionLabelBytes = 16;

/// All of U3.
inline constexpr core::FlashRegion kU3FsRegion = core::FlashRegion::make(
    core::FlashOffset{core::Size<core::bytes>{0}}, kGd25q128Bytes).value();

static_assert(kU3FsRegion.end() <= core::FlashOffset{kW25q128jvBytes});
static_assert(kU3FsRegion.length().value() % kSectorBytes == 0);

}  // namespace storage
