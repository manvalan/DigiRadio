// uses-cert: stamp-file GOLD 9BCD-AE46-A16C-5155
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
static_assert(kEspCodeInvalidResponse == ESP_ERR_INVALID_RESPONSE);

namespace {

/// Configuration of the bus on the pins, with no internal pull-ups.
// uses-cert: stamp GOLD 9B09-6390-04B6-662D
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
// uses-cert: stamp GOLD DB87-5B4E-4D6F-39D6
i2c_device_config_t deviceConfig(std::uint8_t address)
{
    i2c_device_config_t config{};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = address;
    config.scl_speed_hz = kI2cSclHz;
    return config;
}

/// Adds the device at the address to the bus and hands out its handle.
// uses-cert: stamp GOLD 46B4-6EC2-21BD-906D
esp_err_t addDevice(i2c_master_bus_handle_t bus, std::uint8_t address,
    i2c_master_dev_handle_t& device)
{
    const i2c_device_config_t config = deviceConfig(address);
    return i2c_master_bus_add_device(bus, &config, &device);
}

/// Adds the device, runs the transfer on it and removes it again. Returns
/// the first error.
template <typename Transfer>
// uses-cert: stamp GOLD 5C53-644B-DBB5-6651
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

/// Number of bytes read, when the transfer succeeded.
// uses-cert: stamp GOLD 33EA-7DFE-42B3-004E
platform::PlatformResult<std::size_t> bytesRead(
    const platform::PlatformStatus& status, std::size_t count)
{
    return status.transform([count] { return count; });
}

}  // namespace

// uses-cert: stamp GOLD 1A79-B9EF-DCFE-395D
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

// uses-cert: stamp GOLD 71C5-50E5-8365-8161
IdfI2cBus::~IdfI2cBus()
{
    // A destructor has nobody to report to.
    static_cast<void>(i2c_del_master_bus(bus_));
}

// uses-cert: stamp GOLD 3FE2-B018-21C2-5A3B
platform::PlatformStatus IdfI2cBus::probe(
    std::uint8_t address, platform::I2cTiming timing)
{
    return statusOf(i2c_master_probe(
        bus_, address, static_cast<int>(timing.timeoutMs)));
}

// uses-cert: stamp GOLD D894-29D2-3A86-D67C
platform::PlatformStatus IdfI2cBus::write(
    std::uint8_t address, std::span<const std::uint8_t> data,
    platform::I2cTiming timing)
{
    const esp_err_t code = onDevice(bus_, address, [&](auto device) {
        return i2c_master_transmit(device, data.data(), data.size(),
            static_cast<int>(timing.timeoutMs));
    });
    return transferStatus(code, address, timing);
}

// uses-cert: stamp GOLD 2121-0D67-405A-FF5F
platform::PlatformResult<std::size_t> IdfI2cBus::read(
    std::uint8_t address, std::span<std::uint8_t> buffer,
    platform::I2cTiming timing)
{
    const esp_err_t code = onDevice(bus_, address, [&](auto device) {
        return i2c_master_receive(device, buffer.data(), buffer.size(),
            static_cast<int>(timing.timeoutMs));
    });
    return bytesRead(
        transferStatus(code, address, timing), buffer.size());
}

// uses-cert: stamp GOLD 1E64-02D4-C392-4CEF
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
    return bytesRead(
        transferStatus(code, exchange.address, exchange.timing),
        exchange.reply.size());
}

// uses-cert: stamp GOLD 664B-33D5-8CAF-ECD3
platform::PlatformStatus IdfI2cBus::transferStatus(
    esp_err_t code, std::uint8_t address, platform::I2cTiming timing)
{
    if (code == ESP_OK) {
        return {};
    }
    esp_err_t probed = ESP_OK;
    if (code == ESP_ERR_INVALID_RESPONSE) {
        probed = i2c_master_probe(
            bus_, address, static_cast<int>(timing.timeoutMs));
    }
    return std::unexpected(classifyFailedTransfer(code, probed));
}

}  // namespace platform_shell
