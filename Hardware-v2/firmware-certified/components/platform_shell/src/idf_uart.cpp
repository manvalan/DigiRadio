// uses-cert: stamp-file GOLD D15B-E1DD-B200-CCF9
/// @file
/// ESP-IDF forwarders of one UART port.

#include "platform_shell/idf_uart.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

namespace {

/// The port number as the ESP-IDF driver takes it.
// uses-cert: stamp GOLD AB86-AF2F-DC9B-FC36
uart_port_t idfPort(platform::UartPortId port)
{
    return static_cast<uart_port_t>(port);
}

/// The wait in ticks of the scheduler.
// uses-cert: stamp GOLD 794A-FDB7-6B84-4196
TickType_t ticksOf(platform::RxTimeout timeout)
{
    return pdMS_TO_TICKS(
        static_cast<std::uint32_t>(timeout.value().value()));
}

}  // namespace

// uses-cert: stamp GOLD 10B7-3614-AC5A-4ECC
platform::PlatformResult<core::Size<core::bytes>> IdfUart::write(
    std::span<const std::uint8_t> data)
{
    return sentBytes(uart_write_bytes(
        idfPort(port_), data.data(), data.size()));
}

// uses-cert: stamp GOLD B489-8158-23D5-0CDD
platform::PlatformResult<core::Size<core::bytes>> IdfUart::read(
    std::span<std::uint8_t> buffer, platform::RxTimeout timeout)
{
    return receivedBytes(uart_read_bytes(idfPort(port_),
        buffer.data(), buffer.size(), ticksOf(timeout)));
}

}  // namespace platform_shell
