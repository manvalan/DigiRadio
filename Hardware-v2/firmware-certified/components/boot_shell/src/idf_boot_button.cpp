// uses-cert: stamp-file GOLD 4181-5094-D7E1-33D4
/// @file
/// The BOOT button, read through the GPIO seam.

#include "boot_shell/idf_boot_button.hpp"

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot/button.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD C4F9-A8C3-2EC0-49B8
IdfBootButton::IdfBootButton(IEspGpioApi& gpio) noexcept
    : gpio_(gpio),
      usable_(gpio.configureInputPullUp(boot::kBootButtonGpio).has_value())
{
}

// uses-cert: stamp GOLD 69C0-15B5-64C8-383B
boot::ButtonLevel IdfBootButton::read() const
{
    if (!usable_) {
        return boot::ButtonLevel::Released;
    }
    const std::uint8_t level = gpio_.readLevel(boot::kBootButtonGpio);
    return level == boot::kButtonPressedLevel ? boot::ButtonLevel::Pressed
                                              : boot::ButtonLevel::Released;
}

// uses-cert: stamp GOLD E18D-608F-157E-5DAB
bool IdfBootButton::isUsable() const noexcept
{
    return usable_;
}

}  // namespace boot_shell
