// uses-cert: stamp-file GOLD 5E4F-8EF0-D433-97E4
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

}  // namespace radio_test
