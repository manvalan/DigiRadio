// uses-cert: stamp-file GOLD FA8A-FAEF-02F1-4D59
/// @file
/// CRC-32 of a byte sequence, used to detect corruption.
#pragma once

#include <cstdint>
#include <span>

#include "core/ids.hpp"

namespace core {

/// CRC-32 (IEEE 802.3, reflected) of the bytes.
[[nodiscard]] Crc32 crc32(std::span<const std::uint8_t> bytes) noexcept;

}  // namespace core
