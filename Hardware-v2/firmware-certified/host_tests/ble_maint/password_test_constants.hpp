// uses-cert: stamp-file GOLD E7F9-726B-372D-8C45
/// @file
/// Limits of the maintenance password approved by the Architect. They are
/// written here on purpose, apart from the production constants, so that a
/// change of the production limit makes the tests fail.
#pragma once

#include <cstddef>
#include <cstdint>

namespace ble_maint_test {

/// Shortest maintenance password in bytes, as approved.
constexpr std::size_t kApprovedMinPasswordBytes = 12;

/// Longest maintenance password in bytes, as approved.
constexpr std::size_t kApprovedMaxPasswordBytes = 64;


/// Fill byte of the salt of the stored hash in the check tests.
constexpr std::uint8_t kHashSaltFill = 0x11;

/// Mask that inverts one bit of a byte.
constexpr std::uint8_t kOneBitMask = 1;

}  // namespace ble_maint_test
