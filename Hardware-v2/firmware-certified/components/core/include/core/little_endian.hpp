// uses-cert: stamp-file GOLD 28AE-5C2A-E990-312E
/// @file
/// 32-bit numbers spelled as four bytes, the lowest byte first.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace core {

/// Appends the value to out as four little-endian bytes.
void appendU32Le(std::vector<std::uint8_t>& out, std::uint32_t value);

/// The number stored in the four little-endian bytes of data that start at
/// offset. The caller guarantees that data holds all four of them.
std::uint32_t readU32Le(std::span<const std::uint8_t> data,
                        std::size_t offset);

}  // namespace core
