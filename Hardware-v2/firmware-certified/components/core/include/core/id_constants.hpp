// uses-cert: stamp-file GOLD 7582-19AC-1787-28C4
/// @file
/// Lengths of the byte identifiers.
#pragma once

#include <cstddef>

namespace core {

/// Bytes of a SHA-256 digest.
constexpr std::size_t kSha256DigestLength = 32;

/// Bytes of an EUI-64.
constexpr std::size_t kEui64Length = 8;

/// Bytes of a MAC address (MAC-48).
constexpr std::size_t kMacAddressLength = 6;

}  // namespace core
