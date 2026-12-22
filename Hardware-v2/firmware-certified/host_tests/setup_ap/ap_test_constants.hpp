// uses-cert: stamp-file GOLD 46B0-8EA9-556A-6AF5
/// @file
/// Values of the tests of the access point.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/id_constants.hpp"

namespace setup_ap_test {

/// The bytes of a board address.
using MacBytes = std::array<std::uint8_t, core::kMacAddressLength>;

/// A board address ending in CC 4D.
constexpr MacBytes kMac{0x10, 0x20, 0x30, 0x40, 0xCC, 0x4D};

/// An address ending in bytes with leading zeros.
constexpr MacBytes kMacWithZeros{0x10, 0x20, 0x30, 0x40, 0x00, 0x0A};

/// A passphrase of the shortest length.
constexpr char kShortestPassphrase[] = "abcdefgh";

/// One byte less than WPA2 allows.
constexpr char kTooShortPassphrase[] = "abcdefg";

/// The longest passphrase WPA2 allows.
constexpr std::size_t kLongestBytes = 63;

/// One byte more than WPA2 allows.
constexpr std::size_t kTooLongBytes = 64;

}  // namespace setup_ap_test
