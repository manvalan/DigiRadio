// uses-cert: stamp-file GOLD E38E-58C3-3ACB-DEBE
/// @file
/// ESP-IDF implementation of the lines of one UART port.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/uart_lines.hpp"

namespace platform_shell {

/// The TX and RX lines of a UART port whose driver this class installs.
/// Without flow control, 8 data bits, no parity, 1 stop bit. Compiled for
/// the target only.
// uses-cert: stamp GOLD 1048-9DEE-E96E-45AA
class IdfUartLines final : public platform::IUartLines {
public:
    /// Sets up and installs the driver of the port, once for the program,
    /// and leaves the lines released.
    [[nodiscard]] static platform::PlatformResult<IdfUartLines> install(
        const platform::UartLinkConfig& config);

    /// Routes TX and RX to the port and drops the bytes received before.
    [[nodiscard]] platform::PlatformStatus connect() override;

    /// Makes TX and RX plain inputs without pull, off the port.
    [[nodiscard]] platform::PlatformStatus release() override;

private:
    // uses-cert: stamp GOLD E6AB-0D8A-32DD-E9CB
    explicit IdfUartLines(const platform::UartLinkConfig& config) noexcept
        : config_{config}
    {
    }

    platform::UartLinkConfig config_;
};

}  // namespace platform_shell
