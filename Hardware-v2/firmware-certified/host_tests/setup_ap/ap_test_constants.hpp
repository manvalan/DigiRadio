// uses-cert: stamp-file GOLD 8934-3F77-B450-6C8B
/// @file
/// Values of the tests of the access point.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/id_constants.hpp"
#include "core/quantity.hpp"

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

/// The start of the run.
constexpr core::Delay<core::ms> kStart{0};

/// One millisecond before the access point is due.
constexpr core::Delay<core::ms> kJustBeforeOpen{119999};

/// The instant the access point is due, counted from a loss at the start.
constexpr core::Delay<core::ms> kOpenDue{120000};

/// The station is on the network.
constexpr core::Delay<core::ms> kJoinedAt{60000};

/// The network is lost again.
constexpr core::Delay<core::ms> kLostAgainAt{61000};

/// One millisecond before the second loss is old enough.
constexpr core::Delay<core::ms> kJustBeforeSecondDue{180999};

/// The second loss is old enough.
constexpr core::Delay<core::ms> kSecondDue{181000};

/// A long time.
constexpr core::Delay<core::ms> kOneHour{3600000};

}  // namespace setup_ap_test
