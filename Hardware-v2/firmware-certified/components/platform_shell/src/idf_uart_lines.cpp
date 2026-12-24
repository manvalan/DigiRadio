// uses-cert: stamp-file GOLD FB1A-163C-3541-7BA3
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
// uses-cert: stamp GOLD F98A-4A0C-3C02-F67C
uart_port_t portOf(const platform::UartLinkFields& link)
{
    return static_cast<uart_port_t>(std::to_underlying(link.port));
}

/// The bit of the GPIO in a pin mask.
// uses-cert: stamp GOLD D2DC-FEC4-0726-2F3A
std::uint64_t maskOf(platform::GpioNumber gpio)
{
    return std::uint64_t{1} << std::to_underlying(gpio);
}

/// Speed and frame of the port.
// uses-cert: stamp GOLD CF0E-97E7-5D92-AAAB
platform::PlatformStatus setUpPort(const platform::UartLinkFields& link)
{
    uart_config_t setup{};
    setup.baud_rate = static_cast<int>(std::to_underlying(link.baud));
    setup.data_bits = UART_DATA_8_BITS;
    setup.parity = UART_PARITY_DISABLE;
    setup.stop_bits = UART_STOP_BITS_1;
    setup.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    setup.source_clk = UART_SCLK_DEFAULT;
    return statusOf(espCodeOf(uart_param_config(portOf(link), &setup)));
}

/// The driver with a receive buffer and no send buffer.
// uses-cert: stamp GOLD 5DF2-3116-D9F6-A724
platform::PlatformStatus installDriver(const platform::UartLinkFields& link)
{
    const auto rxBytes =
        static_cast<int>(std::to_underlying(link.rxBuffer));
    return statusOf(espCodeOf(uart_driver_install(
        portOf(link), rxBytes, 0, 0, nullptr, 0)));
}

}  // namespace

// uses-cert: stamp GOLD 5195-1B1B-9D01-1994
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

// uses-cert: stamp GOLD 71EB-E2DF-EB2A-B495
platform::PlatformStatus IdfUartLines::connect()
{
    const auto& link = config_.fields();
    const auto routed = statusOf(espCodeOf(uart_set_pin(portOf(link),
        std::to_underlying(link.tx), std::to_underlying(link.rx),
        UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE)));
    return routed.and_then([&link] {
        return statusOf(espCodeOf(uart_flush_input(portOf(link))));
    });
}

// uses-cert: stamp GOLD 656D-0126-9F93-82A5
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
    return statusOf(espCodeOf(gpio_config(&floating)));
}

}  // namespace platform_shell
