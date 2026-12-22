// uses-cert: stamp-file GOLD 3988-0D9C-2AF9-A12B
/// @file
/// CRC-32 of a byte sequence, used to detect corruption of stored data.
#pragma once

#include <cstdint>
#include <span>

namespace core {

/// CRC-32 (IEEE 802.3, reflected) of the bytes. The same bytes always give
/// the same value, and any single corrupted byte changes it.
std::uint32_t crc32(std::span<const std::uint8_t> bytes);

}  // namespace core
