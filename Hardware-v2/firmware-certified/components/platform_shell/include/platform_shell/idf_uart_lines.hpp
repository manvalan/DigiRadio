// uses-cert: stamp-file GOLD 85AF-FF24-B104-D32B
/// @file
/// ESP-IDF implementation of the lines of one UART port.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/uart_lines.hpp"

namespace platform_shell {

/// The TX and RX lines of a UART port whose driver this class installs.
/// Without flow control, 8 data bits, no parity, 1 stop bit. Compiled for
/// the target only.
// uses-cert: stamp GOLD AE8C-F68D-DDFD-1954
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
    // uses-cert: stamp GOLD 6FED-91FD-07A8-7353
    explicit IdfUartLines(const platform::UartLinkConfig& config) noexcept
        : config_{config}
    {
    }

    platform::UartLinkConfig config_;
};

}  // namespace platform_shell
