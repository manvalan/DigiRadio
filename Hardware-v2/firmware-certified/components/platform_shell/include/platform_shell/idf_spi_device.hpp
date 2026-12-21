/// @file
/// ESP-IDF implementation of one SPI device.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "driver/spi_master.h"
#include "platform/platform_error.hpp"
#include "platform/spi_device.hpp"

namespace platform_shell {

/// One device on an SPI bus, driven by the ESP-IDF master driver in full
/// duplex. Compiled for the target only.
class IdfSpiDevice final : public platform::ISpiDevice {
public:
    /// Uses a device already added to its bus. The caller keeps the
    /// ownership of the handle.
    explicit IdfSpiDevice(spi_device_handle_t device) noexcept
        : device_{device}
    {
    }

    /// Clocks as many bytes as out holds, so no more than that many are
    /// received.
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    spi_device_handle_t device_;
};

}  // namespace platform_shell
