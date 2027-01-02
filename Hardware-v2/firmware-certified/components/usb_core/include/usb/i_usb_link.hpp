// uses-cert: stamp-file GOLD 0BD4-E9AB-73AE-D467
/// @file
/// Port over the USB stack and its PHY.
#pragma once

#include <cstdint>

#include "usb/usb_types.hpp"

namespace usb {

/// What an install gave.
enum class InstallResult : std::uint8_t {
    /// PHY on, stack running, D+ pull-up on: the host may enumerate.
    Installed,
    /// The PHY or the stack could not start; nothing stays on.
    Failed,
};

/// The OTG port as the USB side drives it: the real one is TinyUSB of
/// esp_tinyusb at high speed on the UTMI PHY.
// uses-cert: stamp GOLD C4F6-A54B-73A5-A688
class IUsbLink {
public:
    /// Lets the concrete link release its resources.
    virtual ~IUsbLink() = default;

    /// Switches the PHY on and starts the stack, which connects at once.
    [[nodiscard]] virtual InstallResult install() = 0;

    /// Turns the D+ pull-up on: the host sees the device.
    virtual void connect() = 0;

    /// Turns the D+ pull-up off: the host sees the device leave.
    virtual void disconnect() = 0;

    /// Stops the stack and switches the PHY off.
    virtual void uninstall() = 0;

    /// Whether a host configured the device.
    [[nodiscard]] virtual bool mounted() const = 0;

    /// The speed the host negotiated, meaningful while mounted.
    [[nodiscard]] virtual UsbSpeed speed() const = 0;
};

}  // namespace usb
