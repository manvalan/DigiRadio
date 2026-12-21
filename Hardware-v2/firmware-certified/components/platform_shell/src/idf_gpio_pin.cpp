// uses-cert: stamp-file GOLD A8CE-B529-7E93-5C71
/// @file
/// ESP-IDF forwarders of one GPIO pin.

#include "platform_shell/idf_gpio_pin.hpp"

#include <cstdint>

#include "driver/gpio.h"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD 248E-75AB-AE13-0FAE
platform::PlatformStatus IdfGpioPin::setOutput(std::uint8_t level)
{
    const auto pin = static_cast<gpio_num_t>(gpio_.value());
    // A pull left from before would fight the driven level through the
    // pad; the board pulls what needs pulling.
    const auto unpulled =
        statusOf(gpio_set_pull_mode(pin, GPIO_FLOATING));
    if (!unpulled) {
        return unpulled;
    }
    const auto latched = statusOf(gpio_set_level(pin, level));
    if (!latched) {
        return latched;
    }
    return statusOf(gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT));
}

// uses-cert: stamp GOLD E4E6-3729-10A4-C02B
platform::PlatformResult<std::uint8_t> IdfGpioPin::readLevel() const
{
    return static_cast<std::uint8_t>(
        gpio_get_level(static_cast<gpio_num_t>(gpio_.value())));
}

// uses-cert: stamp GOLD 148C-21F8-2ABD-5F20
platform::PlatformStatus IdfGpioPin::releaseToHighZ()
{
    const auto pin = static_cast<gpio_num_t>(gpio_.value());
    const auto unpulled =
        statusOf(gpio_set_pull_mode(pin, GPIO_FLOATING));
    if (!unpulled) {
        return unpulled;
    }
    return statusOf(gpio_set_direction(pin, GPIO_MODE_INPUT));
}

}  // namespace platform_shell
