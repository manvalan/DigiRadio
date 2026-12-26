// uses-cert: stamp-file GOLD DE3D-3E48-39C6-B19F
/// @file
/// 16 and 32-bit numbers spelled as bytes, the lowest byte first.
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

/// Appends the value to out as two little-endian bytes.
void appendU16Le(std::vector<std::uint8_t>& out, std::uint16_t value);

/// The number stored in the two little-endian bytes of data that start at
/// offset. The caller guarantees that data holds both of them.
std::uint16_t readU16Le(std::span<const std::uint8_t> data,
                        std::size_t offset);

}  // namespace core
