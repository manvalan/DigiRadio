// uses-cert: stamp-file GOLD E18C-6142-01FF-92D7
/// @file
/// Constants used only by the host tests of the roaming policy.
#pragma once

#include <array>
#include <cstdint>

#include "boot/roam_types.hpp"

#include "core/quantity.hpp"

namespace roam_test {

/// Signal under the roaming threshold.
constexpr core::Level<core::dBm> kWeak{-78};

/// Signal over the roaming threshold.
constexpr core::Level<core::dBm> kStrong{-60};

/// One dB short of the hysteresis over kWeak.
constexpr core::Level<core::dBm> kJustShort{-71};

/// Exactly the hysteresis over kWeak.
constexpr core::Level<core::dBm> kEnough{-70};

/// A good node.
constexpr core::Level<core::dBm> kGood{-55};

/// A very good node.
constexpr core::Level<core::dBm> kBest{-45};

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

/// Sleep the driver holds by default: modem sleep woken at every DTIM.
constexpr boot::StationPowerSave kSleep = boot::StationPowerSave::MinModem;

/// Address of the node the station is joined to.
constexpr boot::Bssid kCurrent{0xAA, 0, 0, 0, 0, 1};

/// Address of a first candidate.
constexpr boot::Bssid kFirst{0xAA, 0, 0, 0, 0, 2};

/// Address of a second candidate.
constexpr boot::Bssid kSecond{0xAA, 0, 0, 0, 0, 0xFF};

/// Signal of the sample node of the health card, in dBm.
constexpr core::Level<core::dBm> kSampleRssi{-62};

/// Radio channel of the sample node of the health card.
constexpr std::uint8_t kSampleChannel = 11;

/// Moves made by the sample board of the health card.
constexpr std::uint32_t kSampleMoves = 3;

/// Address of the sample node, with every nibble different.
constexpr boot::Bssid kSampleBssid{0xA0, 0x0B, 0xC0, 0xD0, 0x1E, 0xFF};

/// Milliseconds a 32-bit uptime can count before it wraps (2^32).
constexpr std::int64_t kThirtyTwoBitRange = 4294967296;

/// Time given to a scan of the roaming.
constexpr core::Delay<core::ms> kScanLimit{200};

/// Waits after which the radio of the fake has finished.
constexpr int kScanPauses = 3;

/// Waits that fill the time given to a scan.
constexpr int kPausesOfTheLimit = 4;

/// Waits that fill the time given to the end of a stopped scan.
constexpr int kPausesOfTheDrain = 20;

/// Waits after the stop before the fake announces the end.
constexpr int kClosingPauses = 2;

}  // namespace roam_test
