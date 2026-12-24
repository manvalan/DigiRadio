// uses-cert: stamp-file GOLD 7DF4-7F7D-0A69-1306
/// @file
/// The BOOT button, read through the GPIO seam.

#include "boot_shell/idf_boot_button.hpp"

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot/button.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 7D12-6FF1-199B-FFC6
IdfBootButton::IdfBootButton(IEspGpioApi& gpio) noexcept
    : gpio_(gpio),
      usable_(gpio.configureInputPullUp(boot::kBootButtonGpio.value())
                  .has_value())
{
}

// uses-cert: stamp GOLD 7DC7-9751-C71F-301E
boot::ButtonLevel IdfBootButton::read() const
{
    if (!usable_) {
        return boot::ButtonLevel::Released;
    }
    const std::uint8_t level = gpio_.readLevel(boot::kBootButtonGpio.value());
    return level == boot::kButtonPressedLevel ? boot::ButtonLevel::Pressed
                                              : boot::ButtonLevel::Released;
}

// uses-cert: stamp GOLD 0BEC-CC29-2400-8EA4
bool IdfBootButton::isUsable() const noexcept
{
    return usable_;
}

}  // namespace boot_shell
