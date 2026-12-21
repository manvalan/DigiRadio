// uses-cert: stamp-file GOLD 3D4C-B096-1097-BEB9
/// @file
/// Constants used only by the host tests of the roaming policy.
#pragma once

#include <array>
#include <cstdint>

#include "boot/roam_types.hpp"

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
constexpr std::uint32_t kStart = 100000;

/// Time between two readings.
constexpr std::uint32_t kStep = 5000;

/// One millisecond short of the pause between two moves.
constexpr std::uint32_t kJustUnderPause = 59999;

/// Uptime just before the 32-bit counter wraps.
constexpr std::uint32_t kBeforeWrap = 4294950000;

/// Radio channel of the sample nodes.
constexpr std::uint8_t kChannel = 6;

/// Address of the node the station is joined to.
constexpr boot::Bssid kCurrent{0xAA, 0, 0, 0, 0, 1};

/// Address of a first candidate.
constexpr boot::Bssid kFirst{0xAA, 0, 0, 0, 0, 2};

/// Address of a second candidate.
constexpr boot::Bssid kSecond{0xAA, 0, 0, 0, 0, 0xFF};

}  // namespace roam_test
