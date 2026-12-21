// uses-cert: stamp-file GOLD 5291-E730-2E38-E4C8
/// @file
/// Sizes of the NOR flash that the write plan works with.
#pragma once

#include <cstdint>

namespace storage {

/// Smallest block that the flash erases.
inline constexpr std::uint32_t kSectorBytes = 4096;

/// Largest block that one program command writes.
inline constexpr std::uint32_t kPageBytes = 256;

/// Value of every byte of an erased sector.
inline constexpr std::uint8_t kErasedByte = 0xFF;

}  // namespace storage
