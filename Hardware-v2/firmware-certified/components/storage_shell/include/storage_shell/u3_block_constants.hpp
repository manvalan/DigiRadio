// uses-cert: stamp-file GOLD 8D6B-8FE5-EF59-5A1C
/// @file
/// Geometry of the block device of U3 that LittleFS sees. This file holds
/// values only.
#pragma once

#include <cstddef>

namespace storage_shell {

/// Smallest read LittleFS asks for.
inline constexpr std::size_t kBlockReadBytes = 16;
/// Program unit: one page, so a write never crosses a page.
inline constexpr std::size_t kBlockWriteBytes = 256;
/// Erase unit: one sector.
inline constexpr std::size_t kBlockEraseBytes = 4096;

}  // namespace storage_shell
