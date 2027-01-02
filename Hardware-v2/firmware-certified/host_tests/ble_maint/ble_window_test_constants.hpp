// uses-cert: stamp-file GOLD F5CD-DDBD-342A-ADB6
/// @file
/// Instants and lengths of the host tests of the window of the BLE.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace ble_window_test {

/// A duration of the tests.
using Delay = core::Delay<core::ms>;

/// The smallest step of the clock.
inline constexpr Delay kTick{1};

/// A bounce of the mesh: an address lost for 10 s.
inline constexpr Delay kBounce{10000};

/// A short loss of the address, far from opening the window (5 s).
inline constexpr Delay kBlip{5000};

/// When the network falls, well after the boot window (200 s).
inline constexpr Delay kLateFall{200000};

/// Time between two losses of a network that is unstable (2 min).
inline constexpr Delay kDropSpacing{120000};

/// When the network falls, inside the boot window (110 s).
inline constexpr Delay kFallInBootWindow{110000};

/// When the network comes, late in the boot window (80 s).
inline constexpr Delay kLateRise{80000};

/// When an app session begins, inside the boot window (110 s).
inline constexpr Delay kSessionStart{110000};

/// A look just after the boot window (121 s).
inline constexpr Delay kJustAfterBootWindow{121000};

/// Half an hour after the boot.
inline constexpr Delay kHalfHour{1800000};

/// The approved times of the plan (B4, B5, B6), written again here.
inline constexpr Delay kApprovedOpenAfterDown{15000};
/// Minute of network after which the window closes.
inline constexpr Delay kApprovedCloseAfterStable{60000};
/// Losses that make the network unstable.
inline constexpr std::size_t kApprovedUnstableDrops = 3;
/// Ten minutes in which the losses must fall.
inline constexpr Delay kApprovedUnstableWindow{600000};
/// Ten minutes an unstable network holds the window.
inline constexpr Delay kApprovedUnstableHold{600000};
/// Two minutes after the boot.
inline constexpr Delay kApprovedBootWindow{120000};
/// Thirty seconds after a session.
inline constexpr Delay kApprovedSessionGrace{30000};

}  // namespace ble_window_test
