// uses-cert: stamp-file GOLD 8155-E8DA-1658-3E66
/// @file
/// ESP-IDF calls of the audio SPI host.

#include "platform_shell/idf_spi_host_api.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "driver/gpio.h"
#include "platform_shell/error_mapping.hpp"
#include "platform_shell/idf_spi_device.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD 690C-CB22-9634-5AA2
platform::PlatformStatus IdfSpiHostApi::initialize(
    const platform::SpiBusSetup& setup)
{
    spi_bus_config_t config{};
    config.mosi_io_num = setup.pins.mosi.value();
    config.miso_io_num = setup.pins.miso.value();
    config.sclk_io_num = setup.pins.sclk.value();
    config.quadwp_io_num = GPIO_NUM_NC;
    config.quadhd_io_num = GPIO_NUM_NC;
    config.max_transfer_sz = static_cast<int>(setup.maxTransfer.value());
    return statusOf(espCodeOf(
        spi_bus_initialize(SPI2_HOST, &config, SPI_DMA_CH_AUTO)));
}

// uses-cert: stamp GOLD 2C54-358E-54C3-1518
platform::PlatformStatus IdfSpiHostApi::release()
{
    return statusOf(espCodeOf(spi_bus_free(SPI2_HOST)));
}

// uses-cert: stamp GOLD 3497-5CCF-2742-B88A
platform::PlatformResult<platform::SpiHandleId> IdfSpiHostApi::addDevice(
    const platform::SpiDeviceConfig& config)
{
    const auto free = std::ranges::find(handles_, nullptr);
    if (free == handles_.end()) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    spi_device_interface_config_t device{};
    device.clock_speed_hz = config.clock.value();
    device.mode = std::to_underlying(config.mode);
    device.spics_io_num = config.cs.value();
    device.queue_size = config.queue.transactions;
    const platform::SpiHandleId id{static_cast<platform::SpiHandleTag::Rep>(
        free - handles_.begin())};
    return statusOf(espCodeOf(
                        spi_bus_add_device(SPI2_HOST, &device, &*free)))
        .transform([id] { return id; });
}

// uses-cert: stamp GOLD 6EE5-5EEC-228F-1A2E
platform::PlatformStatus IdfSpiHostApi::removeDevice(
    platform::SpiHandleId device)
{
    const spi_device_handle_t handle = handleOf(device);
    if (handle == nullptr) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    const auto removed =
        statusOf(espCodeOf(spi_bus_remove_device(handle)));
    if (removed) {
        handles_[device.value()] = nullptr;
    }
    return removed;
}

// uses-cert: stamp GOLD B3E2-1F72-D662-C973
platform::PlatformResult<core::Size<core::bytes>> IdfSpiHostApi::transfer(
    platform::SpiHandleId device, const platform::SpiFrame& frame)
{
    const spi_device_handle_t handle = handleOf(device);
    if (handle == nullptr) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    return IdfSpiDevice{handle}.transfer(frame.out, frame.in);
}

// uses-cert: stamp GOLD 0E06-CD1F-B7C3-136C
spi_device_handle_t IdfSpiHostApi::handleOf(
    platform::SpiHandleId device) const noexcept
{
    const std::size_t place = device.value();
    return place < handles_.size() ? handles_[place] : nullptr;
}

}  // namespace platform_shell
