/// @file
/// ESP-IDF forwarders of the I2C bus.

#include "platform_shell/idf_i2c_bus.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>

#include "driver/i2c_master.h"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/bus_constants.hpp"
#include "platform_shell/error_mapping.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {

// The host build repeats the ESP-IDF codes; the target build checks them.
static_assert(kEspCodeOk == ESP_OK && kEspCodeFail == ESP_FAIL);
static_assert(kEspCodeInvalidArg == ESP_ERR_INVALID_ARG);
static_assert(kEspCodeInvalidState == ESP_ERR_INVALID_STATE);
static_assert(kEspCodeNotFound == ESP_ERR_NOT_FOUND);
static_assert(kEspCodeTimeout == ESP_ERR_TIMEOUT);

namespace {

/// Configuration of the bus on the pins, with no internal pull-ups.
i2c_master_bus_config_t busConfig(const I2cBusPins& pins)
{
    i2c_master_bus_config_t config{};
    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = static_cast<gpio_num_t>(pins.sda);
    config.scl_io_num = static_cast<gpio_num_t>(pins.scl);
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = kI2cGlitchIgnoreCount;
    config.flags.enable_internal_pullup = 0;
    return config;
}

/// Configuration of the device at a 7-bit address.
i2c_device_config_t deviceConfig(std::uint8_t address)
{
    i2c_device_config_t config{};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = address;
    config.scl_speed_hz = kI2cSclHz;
    return config;
}

/// Adds the device at the address to the bus and hands out its handle.
esp_err_t addDevice(i2c_master_bus_handle_t bus, std::uint8_t address,
    i2c_master_dev_handle_t& device)
{
    const i2c_device_config_t config = deviceConfig(address);
    return i2c_master_bus_add_device(bus, &config, &device);
}

/// Adds the device, runs the transfer on it and removes it again. Returns
/// the first error.
template <typename Transfer>
esp_err_t onDevice(
    i2c_master_bus_handle_t bus, std::uint8_t address, Transfer transfer)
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

/// Number of bytes read, when the ESP-IDF code reports success.
platform::PlatformResult<std::size_t> bytesRead(
    esp_err_t code, std::size_t count)
{
    return statusOf(code).transform([count] { return count; });
}

}  // namespace

platform::PlatformResult<IdfI2cBus> IdfI2cBus::open(const I2cBusPins& pins)
{
    const i2c_master_bus_config_t config = busConfig(pins);
    i2c_master_bus_handle_t bus = nullptr;
    const auto created = statusOf(i2c_new_master_bus(&config, &bus));
    if (!created) {
        return std::unexpected(created.error());
    }
    return platform::PlatformResult<IdfI2cBus>{std::in_place, bus};
}

IdfI2cBus::~IdfI2cBus()
{
    // A destructor has nobody to report to.
    static_cast<void>(i2c_del_master_bus(bus_));
}

platform::PlatformStatus IdfI2cBus::probe(
    std::uint8_t address, platform::I2cTiming timing)
{
    return statusOf(i2c_master_probe(
        bus_, address, static_cast<int>(timing.timeoutMs)));
}

platform::PlatformStatus IdfI2cBus::write(
    std::uint8_t address, std::span<const std::uint8_t> data,
    platform::I2cTiming timing)
{
    return statusOf(onDevice(bus_, address, [&](auto device) {
        return i2c_master_transmit(device, data.data(), data.size(),
            static_cast<int>(timing.timeoutMs));
    }));
}

platform::PlatformResult<std::size_t> IdfI2cBus::read(
    std::uint8_t address, std::span<std::uint8_t> buffer,
    platform::I2cTiming timing)
{
    const esp_err_t code = onDevice(bus_, address, [&](auto device) {
        return i2c_master_receive(device, buffer.data(), buffer.size(),
            static_cast<int>(timing.timeoutMs));
    });
    return bytesRead(code, buffer.size());
}

platform::PlatformResult<std::size_t> IdfI2cBus::writeRead(
    const platform::I2cExchange& exchange)
{
    const esp_err_t code =
        onDevice(bus_, exchange.address, [&](auto device) {
            return i2c_master_transmit_receive(device,
                exchange.request.data(), exchange.request.size(),
                exchange.reply.data(), exchange.reply.size(),
                static_cast<int>(exchange.timing.timeoutMs));
        });
    return bytesRead(code, exchange.reply.size());
}

}  // namespace platform_shell
