// uses-cert: stamp-file GOLD CCFE-6B3A-7A77-9E34
/// @file
/// ESP-IDF implementation of one SPI device.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "driver/spi_master.h"
#include "platform/platform_error.hpp"
#include "platform/spi_device.hpp"

namespace platform_shell {

/// One device on an SPI bus, driven by the ESP-IDF master driver in full
/// duplex. Compiled for the target only.
// uses-cert: stamp GOLD ED2B-38E9-7780-F7AD
class IdfSpiDevice final : public platform::ISpiDevice {
public:
    /// Uses a device already added to its bus. The caller keeps the
    /// ownership of the handle.
    // uses-cert: stamp GOLD 7502-2987-DBCD-482B
    explicit IdfSpiDevice(spi_device_handle_t device) noexcept
        : device_{device}
    {
    }

    /// Clocks as many bytes as out holds, so no more than that many are
    /// received.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    spi_device_handle_t device_;
};

}  // namespace platform_shell
