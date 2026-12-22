// uses-cert: stamp-file GOLD 568B-DAC6-0C12-AA6C
/// @file
/// ESP-IDF implementation of one UART port.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "platform/bus_constants.hpp"
#include "platform/platform_error.hpp"
#include "platform/uart_port.hpp"

namespace platform_shell {

/// One UART port whose ESP-IDF driver the caller has already installed.
/// Compiled for the target only.
// uses-cert: stamp GOLD 6B43-6A27-82C7-196A
class IdfUart final : public platform::IUart {
public:
    /// Names the port without touching the hardware.
    // uses-cert: stamp GOLD 5D78-56F2-072E-B15C
    explicit IdfUart(platform::UartPortId port) noexcept : port_{port} {}

    /// Queues the bytes for sending. Returns how many were taken.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> write(
        std::span<const std::uint8_t> data) override;

    /// Returns when the buffer is full or the time is over, with the bytes
    /// that arrived.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        std::span<std::uint8_t> buffer, platform::RxTimeout timeout) override;

private:
    platform::UartPortId port_;
};

}  // namespace platform_shell
