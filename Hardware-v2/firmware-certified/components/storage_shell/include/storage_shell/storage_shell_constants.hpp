// uses-cert: stamp-file GOLD 2B4F-BDC2-5364-4089
/// @file
/// Unit conversions of the storage adapters.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace storage_shell {

/// Milliseconds in one second.
inline constexpr std::uint64_t kMillisPerSecond = 1000;

/// Microseconds in one millisecond.
inline constexpr std::int64_t kMicrosPerMilli = 1000;

/// Where the volume is mounted.
inline constexpr char kMountPath[] = "/storage";
/// Directory of the slides, the only files of the volume.
inline constexpr char kSlidesPath[] = "/storage/slides";
/// Permissions of the directory; the filesystem keeps none.
inline constexpr unsigned kDirectoryMode = 0775;

/// Flash erased between two yields of a format: one 64 KiB block, the
/// largest block erase of the SPI NOR parts.
inline constexpr core::Size<core::bytes> kFormatEraseBytes{65536};
/// Pause after each erased block: one tick at HZ 100.
inline constexpr std::uint32_t kFormatYieldMs = 10;
/// Longest erase of one such block before esp_flash gives up (IDF 6.1,
/// SPI_FLASH_GENERIC_BLOCK_ERASE_TIMEOUT_MS, used for GD and Winbond parts:
/// the GD25Q127 at 125 C plus 100 ms).
inline constexpr std::uint32_t kBlockEraseWorstMs = 4100;

/// Longest wait for a sector erase before esp_flash gives up (IDF 6.1,
/// SPI_FLASH_GENERIC_SECTOR_ERASE_TIMEOUT_MS): the longest a read of the ID
/// may wait behind the erase of another task.
inline constexpr std::uint32_t kSectorEraseWorstMs = 600;

}  // namespace storage_shell
