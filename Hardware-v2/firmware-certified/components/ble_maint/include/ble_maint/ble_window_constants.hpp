// uses-cert: stamp-file GOLD 860F-E47E-DDD1-918F
/// @file
/// Times and health names of the window of the maintenance BLE: when it is
/// open, and how it is shown.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "core/quantity.hpp"

namespace ble_maint {

/// Time without an address after which the window opens (15 s): longer than
/// the 5-10 s of a mesh roaming bounce.
constexpr core::Delay<core::ms> kBleOpenAfterDown{15000};

/// Time of continuous address after which an open window may close (60 s):
/// longer than the 30 s of the Espressif provisioning.
constexpr core::Delay<core::ms> kBleCloseAfterStable{60000};

/// Losses of the address that make the network unstable.
constexpr std::size_t kBleUnstableDrops = 3;

/// Time in which those losses must fall (10 min).
constexpr core::Delay<core::ms> kBleUnstableWindow{600000};

/// Time an unstable network keeps the window open after its last sign of
/// instability (10 min).
constexpr core::Delay<core::ms> kBleUnstableHold{600000};

/// Time after every boot in which the window is open (120 s).
constexpr core::Delay<core::ms> kBleBootWindow{120000};

/// Time after the end of an app session in which the window stays open
/// (30 s), so that an app that joins again at once still finds the BLE.
constexpr core::Delay<core::ms> kBleAfterSessionGrace{30000};

/// Name of the member of the access section that shows the window.
constexpr char kBleWindowField[] = "ble_window";

/// Member of the window: open or closed.
constexpr char kBleWindowStateField[] = "window";

/// Member of the window: why it is open or closed.
constexpr char kBleWindowWhyField[] = "why";

/// Member of the window: how many times it opened since the boot.
constexpr char kBleWindowCyclesField[] = "cycles";

/// Names of the window states, in the order of WindowState.
constexpr auto kBleWindowStateNames =
    std::to_array<std::string_view>({"closed", "open"});

/// Names of the reasons, in the order of BleWindowReason.
constexpr auto kBleWindowReasonNames = std::to_array<std::string_view>(
    {"no_address", "unstable", "after_boot", "session", "stable"});

}  // namespace ble_maint
