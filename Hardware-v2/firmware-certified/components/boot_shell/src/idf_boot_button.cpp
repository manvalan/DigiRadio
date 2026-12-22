// uses-cert: stamp-file GOLD 7AF8-F241-4890-4AE0
/// @file
/// The BOOT button, read through the GPIO seam.

#include "boot_shell/idf_boot_button.hpp"

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot/button.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 6809-40D2-2E9E-51FD
IdfBootButton::IdfBootButton(IEspGpioApi& gpio) noexcept
    : gpio_(gpio),
      usable_(gpio.configureInputPullUp(boot::kBootButtonGpio.value())
                  .has_value())
{
}

// uses-cert: stamp GOLD 536B-5B9B-BA9B-6FBF
boot::ButtonLevel IdfBootButton::read() const
{
    if (!usable_) {
        return boot::ButtonLevel::Released;
    }
    const std::uint8_t level = gpio_.readLevel(boot::kBootButtonGpio.value());
    return level == boot::kButtonPressedLevel ? boot::ButtonLevel::Pressed
                                              : boot::ButtonLevel::Released;
}

// uses-cert: stamp GOLD E18D-608F-157E-5DAB
bool IdfBootButton::isUsable() const noexcept
{
    return usable_;
}

}  // namespace boot_shell
