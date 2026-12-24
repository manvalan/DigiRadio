// uses-cert: stamp-file GOLD 2C0B-F6ED-72D9-AC03
/// @file
/// ESP-IDF calls of one SPI host.

#include "platform_shell/idf_spi_host_api.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "driver/gpio.h"
#include "platform_shell/error_mapping.hpp"
#include "platform_shell/idf_spi_device.hpp"

namespace platform_shell {
namespace {

/// The driver number of a host of the board.
// uses-cert: stamp GOLD CD9C-C9BF-C7A4-B58B
spi_host_device_t hostOf(platform::SpiHostId host) noexcept
{
    return host == platform::SpiHostId::ExtFlash ? SPI3_HOST : SPI2_HOST;
}

}  // namespace

// uses-cert: stamp GOLD AC98-22CA-9569-D398
IdfSpiHostApi::IdfSpiHostApi(platform::SpiHostId host) noexcept
    : host_{hostOf(host)}
{
}

// uses-cert: stamp GOLD C47F-CD9F-0E8B-90C0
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
        spi_bus_initialize(host_, &config, SPI_DMA_CH_AUTO)));
}

// uses-cert: stamp GOLD 35C7-4369-A51C-E14B
platform::PlatformStatus IdfSpiHostApi::release()
{
    return statusOf(espCodeOf(spi_bus_free(host_)));
}

// uses-cert: stamp GOLD 1C62-5DC9-6B5B-95AB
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
                        spi_bus_add_device(host_, &device, &*free)))
        .transform([id] { return id; });
}

// uses-cert: stamp GOLD 456B-4BD7-04EB-3D2A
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

// uses-cert: stamp GOLD 9470-589B-F463-1022
platform::PlatformResult<core::Size<core::bytes>> IdfSpiHostApi::transfer(
    platform::SpiHandleId device, const platform::SpiFrame& frame)
{
    const spi_device_handle_t handle = handleOf(device);
    if (handle == nullptr) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    return IdfSpiDevice{handle}.transfer(frame.out, frame.in);
}

// uses-cert: stamp GOLD ADC3-1652-0AED-74B2
spi_device_handle_t IdfSpiHostApi::handleOf(
    platform::SpiHandleId device) const noexcept
{
    const std::size_t place = device.value();
    return place < handles_.size() ? handles_[place] : nullptr;
}

}  // namespace platform_shell
