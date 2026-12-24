// uses-cert: stamp-file GOLD CAF1-D0F1-687D-161D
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
// uses-cert: stamp GOLD 6483-A49F-0943-8E5A
uart_port_t idfPort(platform::UartPortId port)
{
    return static_cast<uart_port_t>(port);
}

/// The wait in ticks of the scheduler.
// uses-cert: stamp GOLD 95A8-5A87-0384-32A1
TickType_t ticksOf(platform::RxTimeout timeout)
{
    return pdMS_TO_TICKS(
        static_cast<std::uint32_t>(timeout.value().value()));
}

}  // namespace

// uses-cert: stamp GOLD 1BA3-CFD7-3961-7403
platform::PlatformResult<core::Size<core::bytes>> IdfUart::write(
    std::span<const std::uint8_t> data)
{
    return sentBytes(uart_write_bytes(
        idfPort(port_), data.data(), data.size()));
}

// uses-cert: stamp GOLD AE7E-7BDF-115F-D09D
platform::PlatformResult<core::Size<core::bytes>> IdfUart::read(
    std::span<std::uint8_t> buffer, platform::RxTimeout timeout)
{
    return receivedBytes(uart_read_bytes(idfPort(port_),
        buffer.data(), buffer.size(), ticksOf(timeout)));
}

}  // namespace platform_shell
