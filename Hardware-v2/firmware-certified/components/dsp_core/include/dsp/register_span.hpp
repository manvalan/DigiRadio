// uses-cert: stamp-file GOLD F6BB-C674-ACE8-3D83
/// @file
/// Where a register sits inside the bytes of one write.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace dsp {

/// Byte offset of the register `target` in a write of `data` that starts at
/// `first`; nothing when the write is to memory or does not reach it.
[[nodiscard]] std::optional<std::size_t> registerOffset(std::uint16_t first,
    std::span<const std::uint8_t> data, std::uint16_t target);

}  // namespace dsp
