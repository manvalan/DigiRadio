// uses-cert: stamp-file GOLD E8FB-20EF-0538-E489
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
// uses-cert: stamp GOLD A4F4-BD63-6AC3-A1A2
class ISpiDevice {
public:
    /// Lets the concrete device release its resources.
    virtual ~ISpiDevice() = default;

    /// Clocks out the bytes of out and receives up to in.size() bytes into
    /// in. Returns the number of bytes received.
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
