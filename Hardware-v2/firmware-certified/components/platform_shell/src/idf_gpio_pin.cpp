// uses-cert: stamp-file GOLD D5AD-6DC1-856C-ADEB
/// @file
/// ESP-IDF forwarders of one GPIO pin.

#include "platform_shell/idf_gpio_pin.hpp"

#include "driver/gpio.h"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD 9686-3F8C-9385-2ECC
platform::PlatformStatus IdfGpioPin::setOutput(core::PinLevel level)
{
    const auto pin = static_cast<gpio_num_t>(gpio_.value());
    // A pull left from before would fight the driven level through the
    // pad; the board pulls what needs pulling.
    const auto unpulled =
        statusOf(espCodeOf(gpio_set_pull_mode(pin, GPIO_FLOATING)));
    if (!unpulled) {
        return unpulled;
    }
    const auto latched = statusOf(espCodeOf(
        gpio_set_level(pin, level == core::PinLevel::High ? 1 : 0)));
    if (!latched) {
        return latched;
    }
    return statusOf(
        espCodeOf(gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT)));
}

// uses-cert: stamp GOLD 0DB3-448F-F2CF-119E
platform::PlatformResult<core::PinLevel> IdfGpioPin::readLevel() const
{
    const int read =
        gpio_get_level(static_cast<gpio_num_t>(gpio_.value()));
    return read == 0 ? core::PinLevel::Low : core::PinLevel::High;
}

// uses-cert: stamp GOLD 8F53-1D70-CBFB-E583
platform::PlatformStatus IdfGpioPin::releaseToHighZ()
{
    const auto pin = static_cast<gpio_num_t>(gpio_.value());
    const auto unpulled =
        statusOf(espCodeOf(gpio_set_pull_mode(pin, GPIO_FLOATING)));
    if (!unpulled) {
        return unpulled;
    }
    return statusOf(espCodeOf(gpio_set_direction(pin, GPIO_MODE_INPUT)));
}

}  // namespace platform_shell
