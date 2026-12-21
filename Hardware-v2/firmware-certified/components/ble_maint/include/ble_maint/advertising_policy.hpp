// uses-cert: stamp-file GOLD E89F-5719-C49D-25ED
/// @file
/// Advertising policy of the maintenance BLE: when, and how often, it speaks.
#pragma once

#include <cstdint>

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
// uses-cert: stamp GOLD 6543-5B51-0DF8-FDAD
class AdvertisingPolicy {
public:
    /// Mode for the password state and the Wi-Fi link state. Without a
    /// password the answer is always Off: the channel is never open.
    AdvertisingMode modeFor(PasswordState password, LinkState link) const;

    /// Milliseconds between two advertisements in the given mode.
    std::uint32_t intervalMs(AdvertisingMode mode) const;
};

}  // namespace ble_maint
