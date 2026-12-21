// uses-cert: stamp-file GOLD 5048-FEE3-F102-24FE
/// @file
/// Test values of the core tests: CRC-32 reference vectors.
#pragma once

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

}  // namespace core_test
