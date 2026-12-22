// uses-cert: stamp-file GOLD 78C3-DCB4-352D-ED6A
/// @file
/// The BOOT button, read through the GPIO seam.
#pragma once

#include "boot/button.hpp"
#include "boot_shell/esp_gpio_api.hpp"

namespace boot_shell {

/// Reads the BOOT pin. When the pin cannot be configured it reports the
/// button as released, and isUsable() tells the caller so.
// uses-cert: stamp GOLD 61D2-AD8C-C8CA-7B66
class IdfBootButton final : public boot::IButton {
public:
    /// Configures the BOOT pin through the given seam, which must outlive
    /// the button.
    explicit IdfBootButton(IEspGpioApi& gpio) noexcept;

    /// Level of the button at the moment of the read.
    [[nodiscard]] boot::ButtonLevel read() const override;

    /// True when the pin was configured, so that read() reflects the pin.
    [[nodiscard]] bool isUsable() const noexcept;

private:
    IEspGpioApi& gpio_;
    bool usable_;
};

}  // namespace boot_shell
