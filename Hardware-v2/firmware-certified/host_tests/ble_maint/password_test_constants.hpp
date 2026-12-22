// uses-cert: stamp-file GOLD E3EA-5ECA-9008-A71F
/// @file
/// Limits of the maintenance password approved by the Architect. They are
/// written here on purpose, apart from the production constants, so that a
/// change of the production limit makes the tests fail.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace ble_maint_test {

/// Shortest maintenance password in bytes, as approved.
constexpr std::size_t kApprovedMinPasswordBytes = 12;

/// Longest maintenance password in bytes, as approved.
constexpr std::size_t kApprovedMaxPasswordBytes = 64;


/// Fill byte of the salt of the stored hash in the check tests.
constexpr std::uint8_t kHashSaltFill = 0x11;

/// Fill bytes of the SRP salt and verifier of the fake SRP math.
constexpr std::uint8_t kSrpSaltFill = 0x22;
constexpr std::uint8_t kSrpVerifierFill = 0x33;

/// Mask that inverts one bit of a byte.
constexpr std::uint8_t kOneBitMask = 1;

/// A uptime beyond what 32 bits of milliseconds can count (about 58 days).
constexpr core::Delay<core::ms> kBeyond32BitUptime{5000000000LL};

/// How often a closed BLE looks for a password again, as approved (10 s).
constexpr core::Delay<core::ms> kApprovedRecheck{10000};

}  // namespace ble_maint_test
