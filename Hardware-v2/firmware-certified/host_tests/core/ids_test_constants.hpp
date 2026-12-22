// uses-cert: stamp-file GOLD E218-C960-9185-DDAE
/// @file
/// Values used only by the tests of the identifiers.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace core_test {

/// A register address of the narrow chip.
constexpr std::uint8_t kLowRegister = 0x0B;

/// A higher register address of the same chip.
constexpr std::uint8_t kHighRegister = 0x14;

/// The content of a 16 bit register.
constexpr std::uint16_t kWideContent = 0xC0DE;

/// A CRC-32 value.
constexpr std::uint32_t kSampleCrc = 0xCBF43926;

/// A MAC address.
constexpr std::array<std::uint8_t, 6> kSampleMac{0x02, 0x1A, 0x2B,
                                                 0x3C, 0x4D, 0x5E};

/// The same address with another last byte.
constexpr std::array<std::uint8_t, 6> kOtherMac{0x02, 0x1A, 0x2B,
                                                0x3C, 0x4D, 0x5F};

/// Bytes of a SHA-256 digest.
constexpr std::size_t kDigestBytes = 32;

/// Bytes of an EUI-64.
constexpr std::size_t kEuiBytes = 8;

/// Bytes of a MAC address.
constexpr std::size_t kMacBytes = 6;

}  // namespace core_test
