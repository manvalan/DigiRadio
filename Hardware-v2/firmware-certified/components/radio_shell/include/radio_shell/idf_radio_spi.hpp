// uses-cert: stamp-file GOLD D05B-D5CA-9007-B5C8
/// @file
/// ESP-IDF SPI bus and device of the Si4684. Compiled for the target only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "driver/spi_master.h"
#include "platform_shell/idf_spi_device.hpp"
#include "radio_shell/epoch_spi_device.hpp"

namespace radio_shell {

/// The control SPI bus of the board with the chip select of the tuner. It
/// owns SPI2: a second user of that bus needs a shared owner first.
// uses-cert: stamp GOLD 681C-CCE4-A827-AD64
class IdfRadioSpi final : public IReopenableSpi {
public:
    /// See the interface.
    [[nodiscard]] platform::PlatformStatus reopen() override;

    /// One frame on the open device; NotPowered before the first reopen.
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    /// Removes the device and frees the bus, when open.
    [[nodiscard]] platform::PlatformStatus close();

    /// Adds the chip to the bus that was just set up.
    [[nodiscard]] platform::PlatformStatus addChip();

    spi_device_handle_t handle_ = nullptr;
    std::optional<platform_shell::IdfSpiDevice> device_;
};

}  // namespace radio_shell
