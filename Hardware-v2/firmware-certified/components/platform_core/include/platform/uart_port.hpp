// uses-cert: stamp-file GOLD 03A4-D1DF-8D86-75E8
/// @file
/// Interface of one UART port as the board drivers use it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "platform/bus_constants.hpp"
#include "platform/platform_error.hpp"

namespace platform {

/// The UART controllers the board uses.
enum class UartPortId : std::uint8_t {
    /// UART1, wired to the Bluetooth module.
    Bluetooth = 1,
};

/// One UART port. Reads and writes move bytes; a read that gets nothing
/// in time fails with Timeout, never with a count of zero.
// uses-cert: stamp GOLD 67F2-39C3-4A3D-D81F
class IUart {
public:
    /// Lets the concrete port release its resources.
    virtual ~IUart() = default;

    /// Sends the bytes. Returns the number of bytes sent.
    [[nodiscard]] virtual PlatformResult<core::Size<core::bytes>> write(
        std::span<const std::uint8_t> data) = 0;

    /// Receives up to buffer.size() bytes, waiting at most timeout for
    /// the first one. Returns the number of bytes received, or Timeout when
    /// no byte arrived in time.
    [[nodiscard]] virtual PlatformResult<core::Size<core::bytes>> read(
        std::span<std::uint8_t> buffer, RxTimeout timeout) = 0;

protected:
    /// Only concrete ports are built; copying one would share the line.
    IUart() = default;
    IUart(const IUart&) = delete;
    IUart& operator=(const IUart&) = delete;
};

}  // namespace platform
