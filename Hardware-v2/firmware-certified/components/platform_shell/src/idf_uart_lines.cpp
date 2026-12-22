// uses-cert: stamp-file GOLD A185-D1BA-F761-584B
/// @file
/// ESP-IDF forwarders of the lines of one UART port.

#include "platform_shell/idf_uart_lines.hpp"

#include <cstdint>
#include <utility>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

namespace {

/// The port as the driver names it.
// uses-cert: stamp GOLD 52E8-65C0-8A82-E8D3
uart_port_t portOf(const platform::UartLinkFields& link)
{
    return static_cast<uart_port_t>(std::to_underlying(link.port));
}

/// The bit of the GPIO in a pin mask.
// uses-cert: stamp GOLD EA2F-98DE-A9D1-10F6
std::uint64_t maskOf(platform::GpioNumber gpio)
{
    return std::uint64_t{1} << std::to_underlying(gpio);
}

/// Speed and frame of the port.
// uses-cert: stamp GOLD ECA9-DDD4-E9D7-EB21
platform::PlatformStatus setUpPort(const platform::UartLinkFields& link)
{
    uart_config_t setup{};
    setup.baud_rate = static_cast<int>(std::to_underlying(link.baud));
    setup.data_bits = UART_DATA_8_BITS;
    setup.parity = UART_PARITY_DISABLE;
    setup.stop_bits = UART_STOP_BITS_1;
    setup.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    setup.source_clk = UART_SCLK_DEFAULT;
    return statusOf(uart_param_config(portOf(link), &setup));
}

/// The driver with a receive buffer and no send buffer.
// uses-cert: stamp GOLD 359A-D772-9E81-DAA4
platform::PlatformStatus installDriver(const platform::UartLinkFields& link)
{
    const auto rxBytes =
        static_cast<int>(std::to_underlying(link.rxBuffer));
    return statusOf(uart_driver_install(
        portOf(link), rxBytes, 0, 0, nullptr, 0));
}

}  // namespace

// uses-cert: stamp GOLD DC72-4FBD-8768-C79F
platform::PlatformResult<IdfUartLines> IdfUartLines::install(
    const platform::UartLinkConfig& config)
{
    IdfUartLines lines{config};
    const auto ready = setUpPort(config.fields())
        .and_then([&config] { return installDriver(config.fields()); })
        .and_then([&lines] { return lines.release(); });
    if (!ready) {
        return std::unexpected(ready.error());
    }
    return lines;
}

// uses-cert: stamp GOLD DF44-FEF9-7EA6-F457
platform::PlatformStatus IdfUartLines::connect()
{
    const auto& link = config_.fields();
    const auto routed = statusOf(uart_set_pin(portOf(link),
        std::to_underlying(link.tx), std::to_underlying(link.rx),
        UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    return routed.and_then(
        [&link] { return statusOf(uart_flush_input(portOf(link))); });
}

// uses-cert: stamp GOLD A4CF-AAA2-592C-9758
platform::PlatformStatus IdfUartLines::release()
{
    // gpio_config takes the pins off the UART without the pull-up that
    // gpio_reset_pin would switch on toward an unpowered chip.
    const auto& link = config_.fields();
    gpio_config_t floating{};
    floating.pin_bit_mask = maskOf(link.tx) | maskOf(link.rx);
    floating.mode = GPIO_MODE_INPUT;
    floating.pull_up_en = GPIO_PULLUP_DISABLE;
    floating.pull_down_en = GPIO_PULLDOWN_DISABLE;
    floating.intr_type = GPIO_INTR_DISABLE;
    return statusOf(gpio_config(&floating));
}

}  // namespace platform_shell
