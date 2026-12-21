// uses-cert: stamp-file GOLD E3E2-400B-0418-988D
/// @file
/// The two lines of a UART port as the board wires them: connected to the
/// port only while the chip at the other end has power.
#pragma once

#include <cstddef>
#include <cstdint>

#include "platform/platform_error.hpp"

namespace platform {

/// Number of a UART port of the processor.
enum class UartPort : std::uint8_t {};

/// Number of a GPIO of the processor.
enum class GpioNumber : std::uint8_t {};

/// Speed of a serial line, in bit/s.
enum class BaudRate : std::uint32_t {};

/// Size of a buffer, in bytes.
enum class ByteCount : std::size_t {};

/// What a UART link is made of.
// uses-cert: stamp GOLD 2571-E99B-1785-4C38
struct UartLinkFields {
    /// The port.
    UartPort port;
    /// GPIO of the transmit line.
    GpioNumber tx;
    /// GPIO of the receive line.
    GpioNumber rx;
    /// Speed of the line.
    BaudRate baud;
    /// Size of the receive buffer of the driver.
    ByteCount rxBuffer;
};

/// A UART link whose transmit and receive lines are two different GPIOs.
// uses-cert: stamp GOLD 9CED-1622-7469-C861
class UartLinkConfig {
public:
    /// The link, or BadArgument when TX and RX are the same GPIO.
    [[nodiscard]] static PlatformResult<UartLinkConfig> make(
        const UartLinkFields& fields) noexcept;

    /// What the link is made of.
    [[nodiscard]] const UartLinkFields& fields() const noexcept;

private:
    explicit UartLinkConfig(const UartLinkFields& fields) noexcept;

    UartLinkFields fields_;
};

/// The TX and RX lines of one UART port. A port starts with its lines
/// released, so that it never feeds a chip without power.
// uses-cert: stamp GOLD AA78-E320-9A69-8EFF
class IUartLines {
public:
    /// Lets the concrete lines release their resources.
    virtual ~IUartLines() = default;

    /// Connects the lines to the port and drops the bytes received before.
    [[nodiscard]] virtual PlatformStatus connect() = 0;

    /// Takes the lines off the port and leaves them in high impedance.
    [[nodiscard]] virtual PlatformStatus release() = 0;

protected:
    /// Only concrete lines are built; copying them would share the pins.
    IUartLines() = default;
    IUartLines(IUartLines&&) = default;
    IUartLines(const IUartLines&) = delete;
    IUartLines& operator=(const IUartLines&) = delete;
};

}  // namespace platform
