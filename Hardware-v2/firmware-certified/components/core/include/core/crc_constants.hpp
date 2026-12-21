// uses-cert: stamp-file GOLD 901F-2867-FF14-A593
/// @file
/// Parameters of CRC-32 (IEEE 802.3), in its reflected form.
#pragma once

#include <cstdint>

namespace core {

/// Initial register, all bits set.
constexpr std::uint32_t kCrc32Initial = 0xFFFFFFFF;

/// Mask applied to the register when it is read out.
constexpr std::uint32_t kCrc32XorOut = 0xFFFFFFFF;

/// Reflected generator polynomial.
constexpr std::uint32_t kCrc32Polynomial = 0xEDB88320;

/// Bits folded into the register for each byte.
constexpr std::uint8_t kCrc32BitsPerByte = 8;

}  // namespace core
