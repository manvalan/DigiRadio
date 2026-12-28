// uses-cert: stamp-file GOLD 3427-6B77-86B8-C45A
/// @file
/// Lines and records of the varactor tests, written by hand from AN851
/// (Fig. 18, p. 17) and not taken from the code under test.
#pragma once

#include <array>
#include <cstdint>

namespace radio_test {

/// The DAB row of AN851: VARM -1879 (0xF8A9), VARB 454 (0x01C6). It gives
/// 125 at 5A and 4 at 13F.
constexpr std::int16_t kFactorySlope = -1879;
constexpr std::int16_t kFactoryIntercept = 454;

/// A line of board 1, 12 at 6D and 6 at 12A.
constexpr std::int16_t kBoardSlope = -163;
constexpr std::int16_t kBoardIntercept = 42;

/// The record of that line: version 1, VARM 0xFF5D and VARB 0x002A low byte
/// first, then the CRC-32 (IEEE) of those five bytes, low byte first.
constexpr std::array<std::uint8_t, 9> kBoardRecord{
    0x01, 0x5D, 0xFF, 0x2A, 0x00, 0x17, 0xF1, 0xD6, 0x13};

/// The offset of board 1 at Massa (Q11i): VARM 0, VARB 9, so 9 on the
/// whole band.
constexpr std::int16_t kOffsetIntercept = 9;

/// A line that gives 140 at 5A.
constexpr std::int16_t kSteepSlope = -2441;
constexpr std::int16_t kSteepIntercept = 567;

/// A sound record of that line: right version and CRC.
constexpr std::array<std::uint8_t, 9> kSteepRecord{
    0x01, 0x77, 0xF6, 0x37, 0x02, 0xF2, 0x88, 0xEA, 0xC2};

/// The line of board 1 in a record of version 2, with its right CRC-32
/// (IEEE) of the five bytes, low byte first.
constexpr std::array<std::uint8_t, 9> kOtherVersionRecord{
    0x02, 0x5D, 0xFF, 0x2A, 0x00, 0xC7, 0x8B, 0x76, 0x54};

/// Places in the record of the version and of the CRC.
constexpr std::size_t kRecordVersionAt = 0;
constexpr std::size_t kRecordCrcAt = 5;
constexpr std::uint8_t kOtherVersion = 2;

}  // namespace radio_test
