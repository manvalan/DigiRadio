// uses-cert: stamp-file GOLD 8F53-C44E-EBC9-4569
/// @file
/// Advertising policy of the maintenance BLE: whether, and how often, it
/// speaks.
#pragma once

#include <cstdint>
#include "core/quantity.hpp"

namespace ble_maint {

/// Whether a maintenance password has been set.
enum class PasswordState {
    /// No password was ever set: the channel must stay closed.
    Absent,
    /// A password is stored.
    Present,
};

/// Whether the Wi-Fi link is up.
enum class LinkState {
    /// The Wi-Fi link is down.
    Down,
    /// The Wi-Fi link is up.
    Up,
};

/// Whether the maintenance BLE may run.
enum class WindowState : std::uint8_t {
    /// The stack is stopped.
    Closed,
    /// The stack runs and advertises.
    Open,
};

/// How the channel advertises.
enum class AdvertisingMode {
    /// Not advertising at all: the stack is stopped.
    Off,
    /// Advertising fast, so that the device is found.
    Fast,
};

/// Chooses the advertising mode from the password and the window.
// uses-cert: stamp GOLD 0480-3513-1D28-065C
class AdvertisingPolicy {
public:
    /// Mode for the password state and the window. Without a password the
    /// answer is always Off: the channel is never open. A closed window is
    /// Off too; only an open one advertises.
    AdvertisingMode modeFor(PasswordState password, WindowState window) const;

    /// Time between two advertisements in the given mode.
    core::Delay<core::ms> interval(AdvertisingMode mode) const;
};

}  // namespace ble_maint
