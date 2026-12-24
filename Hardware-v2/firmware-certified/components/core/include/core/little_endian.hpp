// uses-cert: stamp-file GOLD 0E44-CA37-6DD0-61D1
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
