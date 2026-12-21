// uses-cert: stamp-file GOLD 51DC-ACCD-4DFE-2142
/// @file
/// ESP-IDF forwarders of the GPIO seam. The pin configuration is the one the
/// BOOT button needs: an input with the pull-up enabled and no interrupt.

#include "boot_shell/idf_gpio_api.hpp"

#include <cstdint>

#include "boot_shell/esp_result.hpp"
#include "driver/gpio.h"

namespace boot_shell {

// uses-cert: stamp GOLD 2F93-7CE1-E208-22A6
EspResult<void> IdfGpioApi::configureInputPullUp(std::uint8_t pin)
{
    const gpio_config_t config{
        .pin_bit_mask = std::uint64_t{1} << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return statusOf(gpio_config(&config));
}

// uses-cert: stamp GOLD 3D87-A0E9-6DA5-FC2D
std::uint8_t IdfGpioApi::readLevel(std::uint8_t pin) const
{
    return static_cast<std::uint8_t>(
        gpio_get_level(static_cast<gpio_num_t>(pin)));
}

}  // namespace boot_shell
