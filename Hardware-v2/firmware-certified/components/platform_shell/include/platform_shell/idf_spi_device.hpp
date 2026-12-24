// uses-cert: stamp-file GOLD 4B16-6FB1-8BE3-A954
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
// uses-cert: stamp GOLD 0695-E538-9DF0-837B
class IdfSpiDevice final : public platform::ISpiDevice {
public:
    /// Uses a device already added to its bus. The caller keeps the
    /// ownership of the handle.
    // uses-cert: stamp GOLD 145A-C1DE-AD83-AF42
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
