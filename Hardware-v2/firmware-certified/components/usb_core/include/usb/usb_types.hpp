// uses-cert: stamp-file GOLD F614-C8EF-14D0-3737
/// @file
/// The states and decisions of the USB on OTG, as the pure logic sees
/// them.
#pragma once

#include <cstdint>

namespace usb {

/// The cable as the USB sees it: VBUS_GD of the charger, since the
/// ESP32-S31 does not see VBUS by itself.
enum class CableState : std::uint8_t {
    /// The charger was not read, or VBUS_GD could not be.
    Unknown,
    /// No VBUS: no cable.
    Absent,
    /// VBUS: a cable to a computer or a charger.
    Present,
};

/// Speed of the device on the bus.
enum class UsbSpeed : std::uint8_t {
    /// 12 Mbit/s, forced on the HS PHY: the default.
    Full,
    /// 480 Mbit/s, only after a measure on the board allows it.
    High,
};

/// The link as the USB side left it.
enum class LinkState : std::uint8_t {
    /// Stack and PHY not installed: no cable seen yet.
    Off,
    /// Stack and PHY installed, D+ pull-up off: invisible to the host.
    Installed,
    /// D+ pull-up on: the host can enumerate the device.
    Connected,
    /// The host configured the device.
    Mounted,
};

/// What the USB side does after a reading of the cable.
enum class AttachAction : std::uint8_t {
    /// Nothing changes.
    Keep,
    /// Install the PHY and the stack, once, at the first cable.
    Install,
    /// Turn the D+ pull-up on.
    Connect,
    /// Turn the D+ pull-up off.
    Disconnect,
};

}  // namespace usb
