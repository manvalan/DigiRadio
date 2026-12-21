// uses-cert: stamp-file GOLD 9B9B-895A-9A6B-400B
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

// uses-cert: stamp GOLD 5CFF-1E4D-B406-EDF9
platform::PlatformResult<std::size_t> IdfUart::write(
    std::span<const std::uint8_t> data)
{
    return sentBytes(uart_write_bytes(
        static_cast<uart_port_t>(port_), data.data(), data.size()));
}

// uses-cert: stamp GOLD B291-2F40-4F26-63E5
platform::PlatformResult<std::size_t> IdfUart::read(
    std::span<std::uint8_t> buffer, std::uint32_t timeoutMs)
{
    return receivedBytes(uart_read_bytes(static_cast<uart_port_t>(port_),
        buffer.data(), buffer.size(), pdMS_TO_TICKS(timeoutMs)));
}

}  // namespace platform_shell
