// uses-cert: stamp-file GOLD 3AAD-5C84-C9A4-0D9B
/// @file
/// Interface of one UART port as the board drivers use it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"

namespace platform {

/// One UART port. Reads and writes move bytes; a read that gets nothing
/// in time fails with Timeout, never with a count of zero.
// uses-cert: stamp GOLD 0E1C-70CE-8E81-7B03
class IUart {
public:
    /// Lets the concrete port release its resources.
    virtual ~IUart() = default;

    /// Sends the bytes. Returns the number of bytes sent.
    [[nodiscard]] virtual PlatformResult<std::size_t> write(
        std::span<const std::uint8_t> data) = 0;

    /// Receives up to buffer.size() bytes, waiting at most timeoutMs for
    /// the first one. Returns the number of bytes received, or Timeout when
    /// no byte arrived in time.
    [[nodiscard]] virtual PlatformResult<std::size_t> read(
        std::span<std::uint8_t> buffer, std::uint32_t timeoutMs) = 0;

protected:
    /// Only concrete ports are built; copying one would share the line.
    IUart() = default;
    IUart(const IUart&) = delete;
    IUart& operator=(const IUart&) = delete;
};

}  // namespace platform
