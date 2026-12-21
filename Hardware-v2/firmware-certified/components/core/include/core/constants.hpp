// uses-cert: stamp-file GOLD 7CE1-4F88-290E-FC4A
/// @file
/// Named values of the core component.
#pragma once

#include <cstddef>
#include <cstdint>

namespace core {

/// Name reported by the skeleton firmware.
constexpr char kSkeletonName[] = "digiradio-certified";

/// Character between the numbers of a version.
constexpr char kVersionSeparator = '.';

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

// Volume, in tenths of a decibel. Source: design of the common types,
// approved by the Architetto: the app and the previous firmware reach +12 dB.

/// Quietest volume.
constexpr std::int32_t kMinVolumeDeciDecibels = -800;

/// Loudest volume.
constexpr std::int32_t kMaxVolumeDeciDecibels = 120;

/// Loudest volume the radio may start at.
constexpr std::int32_t kMaxStartupVolumeDeciDecibels = -300;

}  // namespace core
