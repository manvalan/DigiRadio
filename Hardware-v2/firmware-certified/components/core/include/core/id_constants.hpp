// uses-cert: stamp-file GOLD E699-7767-4D03-B2AC
/// @file
/// Lengths of the byte identifiers.
#pragma once

#include <cstddef>
#include <cstdint>

namespace core {

/// Bytes of a SHA-256 digest.
constexpr std::size_t kSha256DigestLength = 32;

/// Bytes of an EUI-64.
constexpr std::size_t kEui64Length = 8;

/// Bytes of a MAC address (MAC-48).
constexpr std::size_t kMacAddressLength = 6;

/// Bytes of an IPv4 address (RFC 791).
constexpr std::size_t kIpv4AddressLength = 4;

/// Value of every byte of a memory that was erased or did not answer.
constexpr std::uint8_t kErasedByte = 0xFF;

}  // namespace core
