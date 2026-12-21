// uses-cert: stamp-file GOLD 96AC-621C-D4E3-5EC6
/// @file
/// ESP-IDF implementation of one UART port.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"
#include "platform/uart_port.hpp"

namespace platform_shell {

/// One UART port whose ESP-IDF driver the caller has already installed.
/// Compiled for the target only.
// uses-cert: stamp GOLD D680-E137-BCEC-4D6C
class IdfUart final : public platform::IUart {
public:
    /// Names the port without touching the hardware.
    // uses-cert: stamp GOLD 7CE9-93F5-BFA6-982C
    explicit IdfUart(std::uint8_t port) noexcept : port_{port} {}

    /// Queues the bytes for sending. Returns how many were taken.
    [[nodiscard]] platform::PlatformResult<std::size_t> write(
        std::span<const std::uint8_t> data) override;

    /// Returns when the buffer is full or the time is over, with the bytes
    /// that arrived.
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::span<std::uint8_t> buffer, std::uint32_t timeoutMs) override;

private:
    std::uint8_t port_;
};

}  // namespace platform_shell
