// uses-cert: stamp-file GOLD 8066-F0EF-620A-D018
/// @file
/// Parameters of CRC-32/IEEE, in its reflected form.
#pragma once

#include <cstdint>

namespace storage {

/// Polynomial 0x04C11DB7 with its bits reversed.
inline constexpr std::uint32_t kCrc32Polynomial = 0xEDB88320;

/// Register value before the first byte.
inline constexpr std::uint32_t kCrc32Init = 0xFFFFFFFF;

/// Value combined with the register to give the CRC.
inline constexpr std::uint32_t kCrc32FinalXor = 0xFFFFFFFF;

/// Bits that one byte shifts through the register.
inline constexpr int kCrc32BitsPerByte = 8;

}  // namespace storage
