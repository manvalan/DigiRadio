// uses-cert: stamp-file GOLD C156-B7D1-4CD9-7BAB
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
// uses-cert: stamp GOLD E022-A166-7240-98F4
spi_bus_config_t busConfig()
{
    spi_bus_config_t config{};
    config.mosi_io_num = platform::kPinSpiMosi;
    config.miso_io_num = platform::kPinSpiMiso;
    config.sclk_io_num = platform::kPinSpiSclk;
    config.quadwp_io_num = GPIO_NUM_NC;
    config.quadhd_io_num = GPIO_NUM_NC;
    config.max_transfer_sz = static_cast<int>(radio::kHostLoadHeaderBytes +
                                              radio::kMaxHostLoadPayload);
    return config;
}

}  // namespace

// uses-cert: stamp GOLD 4550-3C6D-E4EA-92B0
platform::PlatformStatus IdfRadioSpi::reopen()
{
    return close().and_then([&] {
        const spi_bus_config_t config = busConfig();
        return platform_shell::statusOf(
            spi_bus_initialize(SPI2_HOST, &config, SPI_DMA_CH_AUTO));
    }).and_then([&] { return addChip(); });
}

// uses-cert: stamp GOLD 81A7-98CF-C45E-C247
platform::PlatformResult<std::size_t> IdfRadioSpi::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    if (!device_) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return device_->transfer(out, in);
}

// uses-cert: stamp GOLD 89FC-DCAE-F37E-EDE9
platform::PlatformStatus IdfRadioSpi::close()
{
    if (!device_) {
        return {};
    }
    device_.reset();
    return platform_shell::statusOf(spi_bus_remove_device(handle_))
        .and_then([] {
            return platform_shell::statusOf(spi_bus_free(SPI2_HOST));
        });
}

// uses-cert: stamp GOLD F437-C90B-C24B-EF93
platform::PlatformStatus IdfRadioSpi::addChip()
{
    spi_device_interface_config_t config{};
    config.clock_speed_hz = static_cast<int>(kRadioSpiClockHz);
    config.mode = kRadioSpiMode;
    config.spics_io_num = platform::kPinSi4684Cs;
    config.queue_size = kRadioSpiQueueSize;
    const auto added = platform_shell::statusOf(
        spi_bus_add_device(SPI2_HOST, &config, &handle_));
    if (added) {
        device_.emplace(handle_);
    }
    return added;
}

}  // namespace radio_shell
