// uses-cert: stamp-file GOLD 34A5-56FD-D6E5-79A8
/// @file
/// Values of the tests of the network list.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace setup_ap_test {

/// A weak signal.
constexpr core::Level<core::dBm> kWeak{-80};
/// A middling signal.
constexpr core::Level<core::dBm> kMiddle{-70};
/// A strong signal.
constexpr core::Level<core::dBm> kStrong{-50};
/// The channel of every record.
constexpr std::uint8_t kChannel = 6;
/// More networks than the list holds.
constexpr std::size_t kCrowd = 25;
/// Entries expected out of a crowd.
constexpr std::size_t kListed = 20;
/// Deadline given to the adapter.
constexpr core::Delay<core::ms> kDeadline{10000};

/// A route deadline shorter than the limit of the adapter.
constexpr core::Delay<core::ms> kShortDeadline{500};

}  // namespace setup_ap_test
