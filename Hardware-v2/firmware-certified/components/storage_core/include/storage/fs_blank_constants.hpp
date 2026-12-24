// uses-cert: stamp-file GOLD 313F-1EF0-02A8-B3DB
/// @file
/// The sample that decides whether U3 is blank. This file holds values
/// only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "storage/fs_region.hpp"
#include "storage/write_plan_constants.hpp"

namespace storage {

/// Sectors sampled at equal distances, the first one included.
inline constexpr std::uint32_t kBlankSampleSectors = 64;

/// Bytes read at the start of each sampled sector. A LittleFS superblock
/// names itself within them.
inline constexpr std::size_t kBlankSampleBytes = 256;

/// Distance between two evenly spaced samples: 256 KiB on 16 MiB.
inline constexpr std::uint32_t kBlankSampleStride =
    static_cast<std::uint32_t>(kU3FsRegion.length().value()) /
    kBlankSampleSectors;

/// The second block of the superblock pair of LittleFS, sampled besides the
/// evenly spaced sectors, which hold the first one.
inline constexpr std::uint32_t kSecondSuperblockOffset = kSectorBytes;

static_assert(kBlankSampleStride % kSectorBytes == 0);

}  // namespace storage
