// uses-cert: stamp-file GOLD CB3C-E5DF-3ADB-E4FA
/// @file
/// Limits of the maintenance password approved by the Architect. They are
/// written here on purpose, apart from the production constants, so that a
/// change of the production limit makes the tests fail.
#pragma once

#include <array>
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

/// Waits between the attempts to bring a failed BLE stack back, as approved:
/// 1 s, doubling, never more than 30 s.
constexpr auto kApprovedRetryWaits = std::to_array<core::Delay<core::ms>>(
    {core::Delay<core::ms>{1000}, core::Delay<core::ms>{2000},
     core::Delay<core::ms>{4000}, core::Delay<core::ms>{8000},
     core::Delay<core::ms>{16000}, core::Delay<core::ms>{30000},
     core::Delay<core::ms>{30000}});

/// How long a board without network is watched.
constexpr core::Delay<core::ms> kQuarterOfAnHour{900000};

/// Shortest and longest password of the board.
constexpr std::size_t kExpectedBoardMinBytes = 12;
constexpr std::size_t kExpectedBoardMaxBytes = 63;

}  // namespace ble_maint_test
