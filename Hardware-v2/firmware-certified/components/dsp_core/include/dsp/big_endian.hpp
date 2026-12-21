// uses-cert: stamp-file GOLD 60BD-1605-E413-CAA0
/// @file
/// Big-endian numbers inside byte sequences.
#pragma once

#include <cstdint>
#include <span>

namespace dsp {

/// The number held by 1 to 4 bytes, high byte first.
[[nodiscard]] std::uint32_t readBigEndian(
    std::span<const std::uint8_t> field);

/// Fills the field with the low bytes of the number, high byte first.
void writeBigEndian(std::span<std::uint8_t> field, std::uint32_t value);

}  // namespace dsp
