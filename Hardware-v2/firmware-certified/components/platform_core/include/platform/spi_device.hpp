// uses-cert: stamp-file GOLD C901-9033-7878-1FA4
/// @file
/// Interface of one SPI device on the shared bus.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"

namespace platform {

/// One SPI device. The chip select line is handled inside the concrete
/// device, so the caller only moves bytes.
// uses-cert: stamp GOLD 37E1-FEB8-CE36-E404
class ISpiDevice {
public:
    /// Lets the concrete device release its resources.
    virtual ~ISpiDevice() = default;

    /// One FULL DUPLEX frame: the reply is clocked in while out is sent, so
    /// in[i] arrives with out[i]. A driver therefore pads its command with
    /// dummy bytes for the reply it expects, and skips the bytes received
    /// while the command was going out. Returns the number of bytes
    /// received into in.
    [[nodiscard]] virtual PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) = 0;

protected:
    /// Only concrete devices are built; copying one would share its chip
    /// select line.
    ISpiDevice() = default;
    ISpiDevice(const ISpiDevice&) = delete;
    ISpiDevice& operator=(const ISpiDevice&) = delete;
};

}  // namespace platform
