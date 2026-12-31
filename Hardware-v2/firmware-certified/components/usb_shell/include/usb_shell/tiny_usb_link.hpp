// uses-cert: stamp-file GOLD 31A0-243A-68AC-5488
/// @file
/// The link over esp_tinyusb at high speed.
#pragma once

#include "usb/i_usb_link.hpp"
#include "usb_shell/cdc_serial.hpp"

namespace usb_shell {

/// The OTG port as esp_tinyusb 3.0.1 drives it on the ESP32-S31: the
/// UTMI PHY at high speed (esp_tinyusb forces it, never full speed), its
/// TinyUSB task, one CDC ACM port. The way image a39c4db3 enumerated at
/// 480 Mbit/s on board 2: tinyusb_driver_install, then
/// tinyusb_cdcacm_init. Compiled for the target only.
// uses-cert: stamp GOLD 488C-4960-BC6A-D142
class TinyUsbLink final : public usb::IUsbLink {
public:
    /// The callbacks of the port reach the serial session through the
    /// binding, which must outlive the link.
    explicit TinyUsbLink(const CdcBinding& binding) noexcept;

    /// The PHY, the TinyUSB task and the CDC port; nothing stays on when
    /// one fails.
    [[nodiscard]] usb::InstallResult install() override;

    /// D+ pull-up on.
    void connect() override;

    /// D+ pull-up off.
    void disconnect() override;

    /// The CDC port, the TinyUSB task and the PHY off.
    void uninstall() override;

    /// Whether the host configured the device.
    [[nodiscard]] bool mounted() const override;

    /// The speed the host negotiated at the last bus reset.
    [[nodiscard]] usb::UsbSpeed speed() const override;

private:
    const CdcBinding& binding_;
};

}  // namespace usb_shell
