// uses-cert: stamp-file GOLD 13D5-1FCE-587E-A2EE
/// @file
/// Constants used only by the host tests of the roaming policy.
#pragma once

#include <array>
#include <cstdint>

#include "boot/roam_types.hpp"

#include "core/quantity.hpp"

namespace roam_test {

/// Signal under the roaming threshold.
constexpr std::int8_t kWeak = -78;

/// Signal over the roaming threshold.
constexpr std::int8_t kStrong = -60;

/// One dB short of the hysteresis over kWeak.
constexpr std::int8_t kJustShort = -71;

/// Exactly the hysteresis over kWeak.
constexpr std::int8_t kEnough = -70;

/// A good node.
constexpr std::int8_t kGood = -55;

/// A very good node.
constexpr std::int8_t kBest = -45;

/// Uptime of the first reading.
constexpr core::Delay<core::ms> kStart{100000};

/// Time between two readings.
constexpr core::Delay<core::ms> kStep{5000};

/// One millisecond short of the pause between two moves.
constexpr core::Delay<core::ms> kJustUnderPause{59999};

/// Uptime just before the 32-bit counter wraps.
constexpr core::Delay<core::ms> kBeforeWrap{4294950000};

/// Radio channel of the sample nodes.
constexpr std::uint8_t kChannel = 6;

/// Address of the node the station is joined to.
constexpr boot::Bssid kCurrent{0xAA, 0, 0, 0, 0, 1};

/// Address of a first candidate.
constexpr boot::Bssid kFirst{0xAA, 0, 0, 0, 0, 2};

/// Address of a second candidate.
constexpr boot::Bssid kSecond{0xAA, 0, 0, 0, 0, 0xFF};

/// Signal of the sample node of the health card, in dBm.
constexpr std::int8_t kSampleRssi = -62;

/// Radio channel of the sample node of the health card.
constexpr std::uint8_t kSampleChannel = 11;

/// Moves made by the sample board of the health card.
constexpr std::uint32_t kSampleMoves = 3;

/// Address of the sample node, with every nibble different.
constexpr boot::Bssid kSampleBssid{0xA0, 0x0B, 0xC0, 0xD0, 0x1E, 0xFF};

/// Milliseconds a 32-bit uptime can count before it wraps (2^32).
constexpr std::int64_t kThirtyTwoBitRange = 4294967296;

}  // namespace roam_test
