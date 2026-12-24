// uses-cert: stamp-file GOLD 6F78-695F-CE4A-1362
/// @file
/// ESP-IDF forwarders of the I2C bus.

#include "platform_shell/idf_i2c_bus.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>

#include "core/quantity.hpp"
#include "driver/i2c_master.h"
#include "platform/byte_count.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/bus_constants.hpp"
#include "platform_shell/error_mapping.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {

// The host build repeats the ESP-IDF codes; the target build checks them.
static_assert(EspCode::Ok == espCodeOf(ESP_OK));
static_assert(EspCode::Fail == espCodeOf(ESP_FAIL));
static_assert(EspCode::InvalidArg == espCodeOf(ESP_ERR_INVALID_ARG));
static_assert(EspCode::InvalidState == espCodeOf(ESP_ERR_INVALID_STATE));
static_assert(EspCode::NotFound == espCodeOf(ESP_ERR_NOT_FOUND));
static_assert(EspCode::Timeout == espCodeOf(ESP_ERR_TIMEOUT));
static_assert(
    EspCode::InvalidResponse == espCodeOf(ESP_ERR_INVALID_RESPONSE));

namespace {

/// The wait as the ESP-IDF driver takes it.
// uses-cert: stamp GOLD 31D6-B35D-DBF9-3130
int millisecondsOf(platform::I2cTimeout timeout)
{
    return static_cast<int>(timeout.value().value());
}

/// Configuration of the bus on the pins, with no internal pull-ups.
// uses-cert: stamp GOLD DA78-02CD-57EA-A69E
i2c_master_bus_config_t busConfig(const I2cBusPins& pins)
{
    i2c_master_bus_config_t config{};
    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = static_cast<gpio_num_t>(pins.sda.value());
    config.scl_io_num = static_cast<gpio_num_t>(pins.scl.value());
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = kI2cGlitchIgnoreCount;
    config.flags.enable_internal_pullup = 0;
    return config;
}

/// Configuration of the device at a 7-bit address.
// uses-cert: stamp GOLD CDEE-C1E0-C8D9-3D84
i2c_device_config_t deviceConfig(core::I2cAddress address)
{
    i2c_device_config_t config{};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = address.value().value();
    config.scl_speed_hz = kI2cSclHz;
    return config;
}

/// Adds the device at the address to the bus and hands out its handle.
// uses-cert: stamp GOLD B60C-AFFD-A536-F1CF
esp_err_t addDevice(i2c_master_bus_handle_t bus, core::I2cAddress address,
    i2c_master_dev_handle_t& device)
{
    const i2c_device_config_t config = deviceConfig(address);
    return i2c_master_bus_add_device(bus, &config, &device);
}

/// Adds the device, runs the transfer on it and removes it again. Returns
/// the first error.
template <typename Transfer>
// uses-cert: stamp GOLD C412-029E-BD1F-9A52
esp_err_t onDevice(
    i2c_master_bus_handle_t bus, core::I2cAddress address, Transfer transfer)
{
    i2c_master_dev_handle_t device = nullptr;
    const esp_err_t added = addDevice(bus, address, device);
    if (added != ESP_OK) {
        return added;
    }
    const esp_err_t moved = transfer(device);
    const esp_err_t removed = i2c_master_bus_rm_device(device);
    return moved != ESP_OK ? moved : removed;
}

/// Number of bytes read, when the transfer succeeded.
// uses-cert: stamp GOLD FAAD-8A06-DF41-155A
platform::PlatformResult<core::Size<core::bytes>> bytesRead(
    const platform::PlatformStatus& status, std::size_t count)
{
    return status.transform(
        [count] { return platform::byteCount(count); });
}

}  // namespace

// uses-cert: stamp GOLD 52CF-C86C-D8A7-7803
platform::PlatformResult<IdfI2cBus> IdfI2cBus::open(const I2cBusPins& pins)
{
    const i2c_master_bus_config_t config = busConfig(pins);
    i2c_master_bus_handle_t bus = nullptr;
    const auto created = statusOf(
        espCodeOf(i2c_new_master_bus(&config, &bus)));
    if (!created) {
        return std::unexpected(created.error());
    }
    return platform::PlatformResult<IdfI2cBus>{std::in_place, bus};
}

// uses-cert: stamp GOLD F7F3-209D-BDC7-55E6
IdfI2cBus::~IdfI2cBus()
{
    // A destructor has nobody to report to.
    static_cast<void>(i2c_del_master_bus(bus_));
}

// uses-cert: stamp GOLD 87B4-3EB5-7B99-D196
platform::PlatformStatus IdfI2cBus::probe(
    core::I2cAddress address, platform::I2cTimeout timeout)
{
    return statusOf(espCodeOf(i2c_master_probe(
        bus_, address.value().value(), millisecondsOf(timeout))));
}

// uses-cert: stamp GOLD 4669-EE5A-9C5B-05B2
platform::PlatformStatus IdfI2cBus::write(
    core::I2cAddress address, std::span<const std::uint8_t> data,
    platform::I2cTimeout timeout)
{
    const esp_err_t code = onDevice(bus_, address, [&](auto device) {
        return i2c_master_transmit(device, data.data(), data.size(),
            millisecondsOf(timeout));
    });
    return transferStatus(code, address, timeout);
}

// uses-cert: stamp GOLD 9FED-B7DA-C714-2821
platform::PlatformResult<core::Size<core::bytes>> IdfI2cBus::read(
    core::I2cAddress address, std::span<std::uint8_t> buffer,
    platform::I2cTimeout timeout)
{
    const esp_err_t code = onDevice(bus_, address, [&](auto device) {
        return i2c_master_receive(device, buffer.data(), buffer.size(),
            millisecondsOf(timeout));
    });
    return bytesRead(
        transferStatus(code, address, timeout), buffer.size());
}

// uses-cert: stamp GOLD 14F5-79A8-E954-DDF9
platform::PlatformResult<core::Size<core::bytes>> IdfI2cBus::writeRead(
    const platform::I2cExchange& exchange)
{
    const esp_err_t code =
        onDevice(bus_, exchange.address, [&](auto device) {
            return i2c_master_transmit_receive(device,
                exchange.request.data(), exchange.request.size(),
                exchange.reply.data(), exchange.reply.size(),
                millisecondsOf(exchange.timeout));
        });
    return bytesRead(
        transferStatus(code, exchange.address, exchange.timeout),
        exchange.reply.size());
}

// uses-cert: stamp GOLD A57F-BD6F-4FB8-3D74
platform::PlatformStatus IdfI2cBus::transferStatus(
    esp_err_t code, core::I2cAddress address, platform::I2cTimeout timeout)
{
    if (code == ESP_OK) {
        return {};
    }
    esp_err_t probed = ESP_OK;
    if (code == ESP_ERR_INVALID_RESPONSE) {
        probed = i2c_master_probe(
            bus_, address.value().value(), millisecondsOf(timeout));
    }
    return std::unexpected(classifyFailedTransfer(
        espCodeOf(code), espCodeOf(probed)));
}

}  // namespace platform_shell
