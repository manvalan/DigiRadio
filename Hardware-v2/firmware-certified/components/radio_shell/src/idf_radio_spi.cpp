// uses-cert: stamp-file GOLD E9D6-AE67-5498-350D
/// @file
/// ESP-IDF SPI bus and device of the Si4684.

#include "radio_shell/idf_radio_spi.hpp"

#include "driver/gpio.h"
#include "platform/board_constants.hpp"
#include "platform_shell/error_mapping.hpp"
#include "radio/radio_constants.hpp"
#include "radio/transport_constants.hpp"
#include "radio_shell/radio_board_constants.hpp"

namespace radio_shell {

namespace {

/// The pins of the bus; the longest frame is a host load.
// uses-cert: stamp GOLD 7FD0-6399-97BC-F87F
spi_bus_config_t busConfig()
{
    spi_bus_config_t config{};
    config.mosi_io_num = platform::kPinSpiMosi.value();
    config.miso_io_num = platform::kPinSpiMiso.value();
    config.sclk_io_num = platform::kPinSpiSclk.value();
    config.quadwp_io_num = GPIO_NUM_NC;
    config.quadhd_io_num = GPIO_NUM_NC;
    config.max_transfer_sz = static_cast<int>(radio::kHostLoadHeaderBytes +
                                              radio::kMaxHostLoadPayload);
    return config;
}

}  // namespace

// uses-cert: stamp GOLD 13C6-4EAA-7391-A420
platform::PlatformStatus IdfRadioSpi::reopen()
{
    return close().and_then([&] {
        const spi_bus_config_t config = busConfig();
        return platform_shell::statusOf(platform_shell::espCodeOf(
            spi_bus_initialize(SPI2_HOST, &config, SPI_DMA_CH_AUTO)));
    }).and_then([&] { return addChip(); });
}

// uses-cert: stamp GOLD 5DCB-D3DD-2016-C0C9
platform::PlatformResult<core::Size<core::bytes>> IdfRadioSpi::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    if (!device_) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return device_->transfer(out, in);
}

// uses-cert: stamp GOLD 5D25-BD83-252E-4F80
platform::PlatformStatus IdfRadioSpi::close()
{
    if (!device_) {
        return {};
    }
    device_.reset();
    return platform_shell::statusOf(platform_shell::espCodeOf(
                                        spi_bus_remove_device(handle_)))
        .and_then([] {
            return platform_shell::statusOf(
                platform_shell::espCodeOf(spi_bus_free(SPI2_HOST)));
        });
}

// uses-cert: stamp GOLD 56CA-0E90-C256-5A47
platform::PlatformStatus IdfRadioSpi::addChip()
{
    spi_device_interface_config_t config{};
    config.clock_speed_hz = static_cast<int>(kRadioSpiClockHz);
    config.mode = kRadioSpiMode;
    config.spics_io_num = platform::kPinSi4684Cs.value();
    config.queue_size = kRadioSpiQueueSize;
    const auto added = platform_shell::statusOf(platform_shell::espCodeOf(
        spi_bus_add_device(SPI2_HOST, &config, &handle_)));
    if (added) {
        device_.emplace(handle_);
    }
    return added;
}

}  // namespace radio_shell
