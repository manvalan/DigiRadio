// uses-cert: stamp-file GOLD 8FA7-BBDC-4135-BB50
/// @file
/// Test values of the core tests: CRC-32 and little-endian vectors.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace core_test {

/// Input of the standard CRC-32 check value.
constexpr std::string_view kCrcCheckInput = "123456789";

/// CRC-32 (IEEE 802.3) of kCrcCheckInput.
constexpr std::uint32_t kCrcCheckValue = 0xCBF43926;

/// Input of the single byte vector: the letter a.
constexpr std::uint8_t kCrcSingleByte = 0x61;

/// CRC-32 (IEEE 802.3) of kCrcSingleByte alone.
constexpr std::uint32_t kCrcSingleByteValue = 0xE8B7BE43;

/// A 32-bit value whose four bytes are all different.
constexpr std::uint32_t kLeValue = 0x04030201;

/// kLeValue as it is stored: lowest byte first.
constexpr std::array<std::uint8_t, 4> kLeBytes{0x01, 0x02, 0x03, 0x04};

/// A value with the top bit of every byte set, to catch sign extension.
constexpr std::uint32_t kLeHighBitsValue = 0xFCFDFEFF;

/// A 16-bit value whose two bytes differ, with the top bit set.
constexpr std::uint16_t kLeShortValue = 0xFE01;

/// kLeShortValue as it is stored: lowest byte first.
constexpr std::array<std::uint8_t, 2> kLeShortBytes{0x01, 0xFE};

/// A byte that precedes a number in a buffer.
constexpr std::uint8_t kLeLeadingByte = 0xAA;

/// Offset of a number that follows one leading byte.
constexpr std::size_t kLeOffsetAfterLead = 1;

}  // namespace core_test
