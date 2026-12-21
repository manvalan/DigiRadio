// uses-cert: stamp-file GOLD A5CC-381A-0B4E-75B3
/// @file
/// 32-bit fields of the stored blobs, least significant byte first.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace svc {

/// Appends the value as four little-endian bytes.
void appendWord(std::vector<std::uint8_t>& out, std::uint32_t value);

/// The number held by the first four bytes.
[[nodiscard]] std::uint32_t readWord(std::span<const std::uint8_t> bytes);

}  // namespace svc
