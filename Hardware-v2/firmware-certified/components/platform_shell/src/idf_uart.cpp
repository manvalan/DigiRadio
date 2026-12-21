/// @file
/// ESP-IDF forwarders of one UART port.

#include "platform_shell/idf_uart.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

platform::PlatformResult<std::size_t> IdfUart::write(
    std::span<const std::uint8_t> data)
{
    return sentBytes(uart_write_bytes(
        static_cast<uart_port_t>(port_), data.data(), data.size()));
}

platform::PlatformResult<std::size_t> IdfUart::read(
    std::span<std::uint8_t> buffer, std::uint32_t timeoutMs)
{
    return receivedBytes(uart_read_bytes(static_cast<uart_port_t>(port_),
        buffer.data(), buffer.size(), pdMS_TO_TICKS(timeoutMs)));
}

}  // namespace platform_shell
