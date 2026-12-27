// uses-cert: stamp-file GOLD 78ED-2557-FECC-D197
/// @file
/// Numbers of the host tests of the slideshow.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Bytes of the data groups the builders write.
constexpr std::uint8_t kGroupFlags = 0x70;
constexpr std::uint8_t kGroupNoCrcFlags = 0x30;
constexpr std::uint8_t kGroupNoSegmentFlags = 0x50;
constexpr std::uint8_t kGroupNoAccessFlags = 0x60;
constexpr std::uint8_t kGroupExtensionFlag = 0x80;
constexpr std::uint8_t kGroupAccess = 0x12;
constexpr std::uint8_t kGroupAccessNoId = 0x02;
constexpr std::uint8_t kGroupAccessShort = 0x11;
constexpr std::uint8_t kGroupAccessLong = 0x1F;
constexpr std::uint16_t kGroupLastBit = 0x8000;
constexpr std::uint16_t kGroupCrcPreset = 0xFFFF;
constexpr std::uint16_t kGroupCrcPolynomial = 0x1021;
constexpr std::uint16_t kGroupCrcTop = 0x8000;
constexpr unsigned kByteBits = 8;
constexpr std::uint16_t kByteMask = 0xFF;

/// Check value of CRC-16/GENIBUS over "123456789".
constexpr std::uint16_t kCrcCheckValue = 0xD64E;

/// Types of data group.
constexpr std::uint8_t kTypeHeader = 3;
constexpr std::uint8_t kTypeBody = 4;
constexpr std::uint8_t kTypeDirectory = 6;

/// Positions inside a group without extension.
constexpr std::size_t kAccessAt = 4;
constexpr std::size_t kSizeAt = 8;

constexpr std::uint16_t kTransport = 0xBEEF;
constexpr std::uint16_t kOtherTransport = 7;
constexpr std::uint16_t kSomeSegment = 3;
constexpr std::uint16_t kTopSegment = 1023;
constexpr std::uint16_t kPastSegment = 1024;

/// Content types of MOT.
constexpr std::uint8_t kImage = 2;
constexpr std::uint8_t kText = 1;
constexpr std::uint16_t kJfif = 1;
constexpr std::uint16_t kPng = 3;
constexpr std::uint16_t kBmp = 2;

constexpr std::uint32_t kCoreSize = 7;
constexpr std::uint32_t kSomeBody = 7;
constexpr std::uint32_t kLargestBody = 65536;
constexpr std::uint32_t kTooLargeBody = 65537;

/// Parameters: PLI and ParamId.
constexpr std::uint8_t kNameShort = 0xCC;
constexpr std::uint8_t kTimeFour = 0x85;
constexpr std::uint8_t kTimeLong = 0xC5;
constexpr std::uint8_t kNameOne = 0x4C;
constexpr std::uint8_t kUnknownNone = 0x04;
constexpr std::uint8_t kUnknownOne = 0x44;
constexpr std::uint8_t kUnknownFour = 0x84;
constexpr std::uint8_t kUnknownLong = 0xC4;
constexpr std::uint8_t kExtendedLength = 0x80;
constexpr std::uint8_t kLatinSet = 0x40;
constexpr std::size_t kLongNameBytes = 80;
constexpr std::size_t kManyNameBytes = 130;

/// TriggerTime words: MJD 60000, 12:34, and 56 seconds.
constexpr std::uint32_t kValid = 0x80000000;
constexpr std::uint32_t kUtcLong = 0x800;
constexpr std::uint32_t kDay = 60000U << 14;
constexpr std::uint32_t kNoon = (12U << 6) | 34U;
constexpr std::uint32_t kBadHour = 24U << 6;
constexpr std::uint32_t kBadMinute = 60U;
constexpr std::uint16_t kSeconds56 = 56U << 10;
constexpr std::uint16_t kSeconds60 = 60U << 10;
/// (60000 - 40587) days, 12:34, from 1970.
constexpr std::int64_t kNoonEpoch = 1677328440;
constexpr std::int64_t kNoonEpochSeconds = 1677328496;

/// Layout of the header core.
constexpr unsigned kCoreBodyShift0 = 20;
constexpr unsigned kCoreBodyShift1 = 12;
constexpr unsigned kCoreBodyShift2 = 4;
constexpr unsigned kCoreSizeShift = 9;
constexpr unsigned kCoreLowShift = 7;
constexpr std::uint32_t kCoreNibble = 0x0F;

/// Bytes of the small slots of the tests, and of a picture in one.
constexpr std::size_t kTestSlot = 64;
constexpr std::size_t kPicture = 16;
constexpr std::size_t kHalfPicture = 8;
constexpr std::uint32_t kThirdId = 3;
constexpr std::size_t kRaces = 400;

/// Segments of the pictures put together: the size of all but the last.
constexpr std::size_t kSegment = 6;
constexpr std::size_t kTail = 4;
constexpr std::size_t kShortSegment = 5;
/// The numbers of the three segments of a kPicture body, and one past them.
constexpr std::uint16_t kSecondNumber = 1;
constexpr std::uint16_t kLastNumber = 2;
constexpr std::uint16_t kBeyondNumber = 3;
/// Filler of a picture behind its signature.
constexpr std::uint8_t kFiller = 0x30;

/// DAB time of the tests, a picture due ten seconds later.
constexpr std::int64_t kNowEpoch = 1677328440;
constexpr std::int64_t kLaterSeconds = 10;
constexpr std::int64_t kAlmostMs = 9999;
constexpr std::uint8_t kTransportType = 5;

/// Counters of a published health of the slideshow.
constexpr std::uint32_t kShownSlides = 7;
constexpr std::uint32_t kDroppedGroups = 3;

/// Publishes of the health of the slideshow raced against the reads.
constexpr std::size_t kSlidePublishes = 1000;

}  // namespace radio_test
