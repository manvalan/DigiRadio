// uses-cert: stamp-file GOLD 6047-7F2A-D8FE-C9F6
/// @file
/// Layout of the MSC data groups that carry MOT objects (ETSI EN 300 401
/// 5.3.3) and limits of the slideshow (ETSI TS 101 499).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "radio/rds_constants.hpp"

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

/// Largest image accepted, and the bytes of each slot.
constexpr std::size_t kSlideMaxBytes = 65536;

/// Slots of the shelf: the picture shown, the one before and one to fill.
constexpr std::size_t kSlideSlots = 3;

/// How a JPEG and a PNG file start.
constexpr std::array<std::byte, 3> kJpegSignature{
    std::byte{0xFF}, std::byte{0xD8}, std::byte{0xFF}};
constexpr std::array<std::byte, 8> kPngSignature{
    std::byte{0x89}, std::byte{0x50}, std::byte{0x4E}, std::byte{0x47},
    std::byte{0x0D}, std::byte{0x0A}, std::byte{0x1A}, std::byte{0x0A}};

/// Header core of MOT (ETSI EN 301 234 6.1): BodySize 28 bits, HeaderSize
/// 13, ContentType 6, ContentSubType 9.
constexpr std::size_t kMotCoreBytes = 7;
constexpr unsigned kMotBodyShift0 = 20;
constexpr unsigned kMotBodyShift1 = 12;
constexpr unsigned kMotBodyShift2 = 4;
constexpr unsigned kMotBodyLowShift = 4;
constexpr std::uint8_t kMotHeaderHighMask = 0x0F;
constexpr unsigned kMotHeaderShift0 = 9;
constexpr unsigned kMotHeaderShift1 = 1;
constexpr unsigned kMotHeaderLowShift = 7;
constexpr std::size_t kMotBodyAt0 = 0;
constexpr std::size_t kMotBodyAt1 = 1;
constexpr std::size_t kMotBodyAt2 = 2;
constexpr std::size_t kMotBodyAt3 = 3;
constexpr std::size_t kMotHeaderAt = 4;
constexpr std::size_t kMotTypeAt = 5;
constexpr std::size_t kMotSubtypeAt = 6;
constexpr unsigned kMotTypeShift = 1;
constexpr std::uint8_t kMotTypeMask = 0x3F;

/// Content types of a picture (ETSI TS 101 756, table 17).
constexpr std::uint8_t kMotImageType = 2;
constexpr std::uint16_t kMotJfifSubtype = 1;
constexpr std::uint16_t kMotPngSubtype = 3;

/// A header update carries no picture, only new parameters of one already
/// sent (ContentType "MOT transport", subtype "Header update").
constexpr std::uint8_t kMotTransportType = 5;
constexpr std::uint16_t kMotUpdateSubtype = 0;

/// Header extension: PLI and ParamId, then the length of the data.
constexpr unsigned kMotPliShift = 6;
constexpr std::uint8_t kMotParamIdMask = 0x3F;
constexpr std::uint8_t kMotPliLong = 3;
constexpr std::size_t kMotPliOneByte = 1;
constexpr std::size_t kMotPliFourBytes = 4;
constexpr std::uint8_t kMotLongExtension = 0x80;
constexpr std::uint8_t kMotLengthMask = 0x7F;
constexpr std::size_t kMotShortLengthBytes = 2;
constexpr std::size_t kMotLongLengthBytes = 3;

/// Parameters the radio reads; every other one is ignored.
constexpr std::uint8_t kMotContentNameId = 0x0C;
constexpr std::uint8_t kMotTriggerTimeId = 0x05;

/// Bytes of a ContentName kept; a longer one is told apart by its CRC-32.
constexpr std::size_t kContentNameMaxBytes = 64;

/// TriggerTime (EN 301 234 6.2.4.1): Validity 1, MJD 17, Rfu 2, UTC flag 1,
/// hours 5, minutes 6, and in the long form seconds 6, milliseconds 10.
constexpr std::size_t kMotShortTimeBytes = 4;
constexpr std::size_t kMotLongTimeBytes = 6;
constexpr std::uint32_t kMotValidityBit = 0x80000000;
constexpr unsigned kMotDayShift = 14;
constexpr std::uint32_t kMotDayMask = 0x1FFFF;
constexpr std::uint32_t kMotUtcBit = 0x800;
constexpr unsigned kMotHourShift = 6;
constexpr std::uint32_t kMotHourMask = 0x1F;
constexpr std::uint32_t kMotMinuteMask = 0x3F;
constexpr unsigned kMotSecondShift = 2;
}  // namespace radio
