// uses-cert: stamp-file GOLD D98A-D71E-7E43-16FA
/// @file
/// Test values of the SRP record and CRC-32 tests: fill bytes and vectors.
#pragma once

#include <cstdint>
#include <string_view>

namespace ble_maint_test {

/// Byte that fills every salt, so that it is easy to recognise.
constexpr std::uint8_t kSaltFill = 0xA5;

/// Byte that fills every verifier, so that it is easy to recognise.
constexpr std::uint8_t kVerifierFill = 0x5C;

/// Mask of the bit that a corruption test inverts.
/// Fill byte of the salt of the hash in the tests.
constexpr std::uint8_t kHashSaltFill = 0x3C;

/// Fill byte of the hash in the tests.
constexpr std::uint8_t kHashFill = 0x96;

constexpr std::uint8_t kFlipMask = 1;

/// Input of the standard CRC-32 check value.
constexpr std::string_view kCrcCheckInput = "123456789";

/// CRC-32 of kCrcCheckInput, the value every CRC-32 implementation returns.
constexpr std::uint32_t kCrcCheckValue = 0xCBF43926;

}  // namespace ble_maint_test
