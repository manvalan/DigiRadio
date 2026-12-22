// uses-cert: stamp-file GOLD 3976-6731-8975-2A84
/// @file
/// Layout of the MSC data groups that carry MOT objects (ETSI EN 300 401
/// 5.3.3) and limits of the slideshow (ETSI TS 101 499).
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio {

/// Data group header: flags and type, then continuity and repetition.
constexpr std::size_t kMscHeaderBytes = 2;
constexpr std::size_t kMscExtensionBytes = 2;
constexpr std::size_t kMscCrcBytes = 2;

/// Flags of the first byte of the header.
constexpr std::uint8_t kMscExtensionFlag = 0x80;
constexpr std::uint8_t kMscCrcFlag = 0x40;
constexpr std::uint8_t kMscSegmentFlag = 0x20;
constexpr std::uint8_t kMscUserAccessFlag = 0x10;
constexpr std::uint8_t kMscTypeMask = 0x0F;

/// Session header: segment field and user access byte, then the TransportId
/// and the end user address.
constexpr std::size_t kMscSegmentFieldBytes = 2;
constexpr std::size_t kMscSessionFixedBytes = 3;
constexpr std::uint16_t kMscLastBit = 0x8000;
constexpr std::uint16_t kMscNumberMask = 0x7FFF;
constexpr std::uint8_t kMscTransportIdFlag = 0x10;
constexpr std::uint8_t kMscAccessLengthMask = 0x0F;
constexpr std::size_t kMscTransportIdBytes = 2;

/// MOT segmentation header: repetition count and segment size.
constexpr std::size_t kMotSegmentationBytes = 2;
constexpr std::uint16_t kMotSegmentSizeMask = 0x1FFF;

/// CRC-16 CCITT of a data group: preset to ones, result complemented.
constexpr std::uint16_t kMscCrcPreset = 0xFFFF;
constexpr std::uint16_t kMscCrcPolynomial = 0x1021;
constexpr std::uint16_t kMscCrcTopBit = 0x8000;
constexpr unsigned kMscByteBits = 8;

/// Segments an object may be split in.
constexpr std::uint16_t kMaxSlideSegments = 1024;

}  // namespace radio
