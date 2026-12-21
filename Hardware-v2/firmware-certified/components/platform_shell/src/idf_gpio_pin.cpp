// uses-cert: stamp-file GOLD E7CF-D2B7-6567-0748
/// @file
/// ESP-IDF forwarders of one GPIO pin.

#include "platform_shell/idf_gpio_pin.hpp"

#include <cstdint>

#include "driver/gpio.h"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD 604F-6BBE-1D35-F7F4
platform::PlatformStatus IdfGpioPin::setOutput(std::uint8_t level)
{
    const auto pin = static_cast<gpio_num_t>(gpio_);
    const auto latched = statusOf(gpio_set_level(pin, level));
    if (!latched) {
        return latched;
    }
    return statusOf(gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT));
}

// uses-cert: stamp GOLD 40AC-4D0A-1746-01C6
platform::PlatformResult<std::uint8_t> IdfGpioPin::readLevel() const
{
    return static_cast<std::uint8_t>(
        gpio_get_level(static_cast<gpio_num_t>(gpio_)));
}

// uses-cert: stamp GOLD 4DE6-4A28-1EF7-4769
platform::PlatformStatus IdfGpioPin::releaseToHighZ()
{
    const auto pin = static_cast<gpio_num_t>(gpio_);
    const auto unpulled =
        statusOf(gpio_set_pull_mode(pin, GPIO_FLOATING));
    if (!unpulled) {
        return unpulled;
    }
    return statusOf(gpio_set_direction(pin, GPIO_MODE_INPUT));
}

}  // namespace platform_shell
