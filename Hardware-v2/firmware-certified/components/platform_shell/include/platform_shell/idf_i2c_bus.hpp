// uses-cert: stamp-file GOLD CEDF-12EE-94ED-25DB
/// @file
/// ESP-IDF implementation of the board I2C bus.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "driver/i2c_master.h"
#include "platform/board_constants.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"

namespace platform_shell {

/// The two lines of the I2C bus; by default those of the board.
// uses-cert: stamp GOLD D27E-38B3-E5D7-2C20
struct I2cBusPins {
    /// GPIO of the data line.
    std::uint8_t sda = platform::kPinI2cSda.value();
    /// GPIO of the clock line.
    std::uint8_t scl = platform::kPinI2cScl.value();
};

/// The I2C bus on controller 0, driven by the ESP-IDF master driver.
/// Each transfer adds its device to the bus and removes it afterwards.
/// Compiled for the target only.
// uses-cert: stamp GOLD 3DBA-394E-8D17-BC04
class IdfI2cBus final : public platform::II2cBus {
public:
    /// Creates the bus on the pins, without internal pull-ups because the
    /// board has its own.
    [[nodiscard]] static platform::PlatformResult<IdfI2cBus> open(
        const I2cBusPins& pins);

    /// Takes ownership of a bus that ESP-IDF created.
    // uses-cert: stamp GOLD B446-5323-F127-BD39
    explicit IdfI2cBus(i2c_master_bus_handle_t bus) noexcept : bus_{bus} {}

    /// Deletes the bus.
    ~IdfI2cBus() override;

    /// Asks whether a device acknowledges the address.
    [[nodiscard]] platform::PlatformStatus probe(
        std::uint8_t address, platform::I2cTiming timing) override;

    /// Sends the bytes to the device.
    [[nodiscard]] platform::PlatformStatus write(
        std::uint8_t address, std::span<const std::uint8_t> data,
        platform::I2cTiming timing) override;

    /// Fills the buffer from the device. The buffer is in internal RAM
    /// and not empty.
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint8_t address, std::span<std::uint8_t> buffer,
        platform::I2cTiming timing) override;

    /// Sends the request, then fills the reply, with a repeated start.
    [[nodiscard]] platform::PlatformResult<std::size_t> writeRead(
        const platform::I2cExchange& exchange) override;

private:
    /// Outcome of a transfer that ended with the code. A refused transfer
    /// probes the address once, to tell a NACK from a bus timeout.
    [[nodiscard]] platform::PlatformStatus transferStatus(
        esp_err_t code, std::uint8_t address, platform::I2cTiming timing);

    i2c_master_bus_handle_t bus_;
};

}  // namespace platform_shell
