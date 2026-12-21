// uses-cert: stamp-file GOLD 9411-9056-BFE7-B3D8
/// @file
/// Little-endian numbers of a reply.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace radio {

/// 16-bit number at offset; the caller guarantees the bytes are there.
[[nodiscard]] std::uint16_t readLe16(std::span<const std::uint8_t> bytes,
                                     std::size_t offset) noexcept;

}  // namespace radio
