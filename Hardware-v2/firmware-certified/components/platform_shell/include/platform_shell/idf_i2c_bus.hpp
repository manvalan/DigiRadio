// uses-cert: stamp-file GOLD 61CC-2D1E-84BB-321C
/// @file
/// ESP-IDF implementation of the board I2C bus.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/gpio_number.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "driver/i2c_master.h"
#include "platform/board_constants.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"

namespace platform_shell {

/// The two lines of the I2C bus; by default those of the board.
// uses-cert: stamp GOLD 4BEF-EBC6-340A-D285
struct I2cBusPins {
    /// GPIO of the data line.
    core::GpioNumber sda = platform::kPinI2cSda;
    /// GPIO of the clock line.
    core::GpioNumber scl = platform::kPinI2cScl;
};

/// The I2C bus on controller 0, driven by the ESP-IDF master driver.
/// Each transfer adds its device to the bus and removes it afterwards.
/// Compiled for the target only.
// uses-cert: stamp GOLD 8CB4-A411-FF05-1815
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
        core::I2cAddress address, platform::I2cTimeout timeout) override;

    /// Sends the bytes to the device.
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout timeout) override;

    /// Fills the buffer from the device. The buffer is in internal RAM
    /// and not empty.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        platform::I2cTimeout timeout) override;

    /// Sends the request, then fills the reply, with a repeated start.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override;

private:
    /// Outcome of a transfer that ended with the code. A refused transfer
    /// probes the address once, to tell a NACK from a bus timeout.
    [[nodiscard]] platform::PlatformStatus transferStatus(
        esp_err_t code, core::I2cAddress address, platform::I2cTimeout timeout);

    i2c_master_bus_handle_t bus_;
};

}  // namespace platform_shell
