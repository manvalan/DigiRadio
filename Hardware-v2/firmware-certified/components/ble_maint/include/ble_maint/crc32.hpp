// uses-cert: stamp-file GOLD D2C6-76D0-0A06-4A19
/// @file
/// CRC-32 of a byte sequence, used to detect corruption of stored records.
#pragma once

#include <cstdint>
#include <span>

namespace ble_maint {

/// CRC-32 (IEEE 802.3, reflected) of the bytes. The same bytes always give
/// the same value, and any single corrupted byte changes it.
std::uint32_t crc32(std::span<const std::uint8_t> bytes);

}  // namespace ble_maint
