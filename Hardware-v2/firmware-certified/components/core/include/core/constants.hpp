// uses-cert: stamp-file GOLD DCE8-EC49-3722-83AB
/// @file
/// Named values of the core component.
#pragma once

#include <cstddef>
#include <cstdint>

namespace core {

/// Name reported by the skeleton firmware.
constexpr char kSkeletonName[] = "digiradio-certified";

/// Bits in one byte; the width of every shift that spells a byte.
constexpr std::size_t kByteBits = 8;

/// Bytes of a 32-bit number.
constexpr std::size_t kU32Bytes = 4;

/// Initial register of CRC-32, all bits set.
constexpr std::uint32_t kCrcInitial = 0xFFFFFFFF;

/// Mask applied to the CRC-32 register when it is read out.
constexpr std::uint32_t kCrcXorOut = 0xFFFFFFFF;

/// Reflected generator polynomial of CRC-32 (IEEE 802.3).
constexpr std::uint32_t kCrcPolynomial = 0xEDB88320;

}  // namespace core
