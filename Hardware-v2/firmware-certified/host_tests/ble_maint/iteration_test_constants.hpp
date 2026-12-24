// uses-cert: stamp-file GOLD BD19-70AC-4772-8FB3
/// @file
/// Test values of the PBKDF2 iterations and of the version 2 record that does
/// not store them.
#pragma once

#include <array>
#include <cstdint>

namespace ble_maint_test {

/// A version 2 record as the former firmware stored it, byte by byte: a
/// 16-byte salt of kSaltFill, a 16-byte verifier of kVerifierFill, a hash salt
/// of 0x11 and the fake hasher's digest of kLegacyPassword at 10000
/// iterations, then the CRC-32.
constexpr auto kLegacyRecord = std::to_array<std::uint8_t>({
    0x02, 0x10, 0x00, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5,
    0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C,
    0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x11,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
    0x11, 0x11, 0x11, 0x87, 0x83, 0x8E, 0x89, 0x52, 0x99, 0x9B, 0x97, 0x9B,
    0x8F, 0x8F, 0x59, 0x9D, 0x8F, 0xA2, 0xA3, 0xA8, 0xA1, 0xA5, 0x98, 0x9B,
    0x97, 0xA2, 0x9D, 0x66, 0xAD, 0xAF, 0xAB, 0xAF, 0xA3, 0xA3, 0x6D, 0xF0,
    0xC2, 0x4A, 0xB5,
});

/// Password whose hash kLegacyRecord holds: plainly fake.
constexpr char kLegacyPassword[] = "fake-stored-password";

/// Iterations of every version 2 record, as approved.
constexpr std::uint32_t kApprovedLegacyIterations = 10000;

/// Iteration bounds of a record, as approved.
constexpr std::uint32_t kApprovedMinIterations = 10000;
constexpr std::uint32_t kApprovedMaxIterations = 100000;

/// An accepted count that is not the default.
constexpr std::uint32_t kOtherIterations = 20000;

/// Counts a record must not declare.
constexpr auto kRefusedIterations =
    std::to_array<std::uint32_t>({0, 9999, 100001, 200000});

}  // namespace ble_maint_test
