// uses-cert: stamp-file GOLD 9411-B22A-40D0-60C0
/// @file
/// Advertising policy of the maintenance BLE: when, and how often, it speaks.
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

/// How the channel advertises.
enum class AdvertisingMode {
    /// Not advertising at all.
    Off,
    /// Advertising slowly, while Wi-Fi is up.
    Slow,
    /// Advertising fast, while Wi-Fi is down, so that the device is found.
    Fast,
};

/// Chooses the advertising mode from the password and the link state.
// uses-cert: stamp GOLD 5E9B-F296-6E71-989A
class AdvertisingPolicy {
public:
    /// Mode for the password state and the Wi-Fi link state. Without a
    /// password the answer is always Off: the channel is never open.
    AdvertisingMode modeFor(PasswordState password, LinkState link) const;

    /// Time between two advertisements in the given mode.
    core::Delay<core::ms> interval(AdvertisingMode mode) const;
};

}  // namespace ble_maint
