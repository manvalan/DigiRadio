// uses-cert: stamp-file GOLD 3C16-239C-153B-F084
/// @file
/// Interface of the I2C bus as the board drivers use it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "platform/bus_constants.hpp"
#include "platform/platform_error.hpp"

namespace platform {

/// One write followed by one read to the same device. The request goes
/// out first, then the reply is filled from the device.
// uses-cert: stamp GOLD 7B95-214D-3279-F51F
struct I2cExchange {
    /// Address of the device on the bus.
    core::I2cAddress address;
    /// Bytes sent to the device, usually the register number first.
    std::span<const std::uint8_t> request;
    /// Buffer that receives the bytes the device answers with.
    std::span<std::uint8_t> reply;
    /// Time limit of the whole exchange.
    I2cTimeout timeout;
};

/// The I2C bus shared by the board drivers. Every call is one transfer.
// uses-cert: stamp GOLD 4E3E-CB1F-F1E4-EA17
class II2cBus {
public:
    /// Lets the concrete bus release its resources.
    virtual ~II2cBus() = default;

    /// Asks the device at the address whether it answers. Ok means the
    /// device acknowledged; Nack means nothing is there.
    [[nodiscard]] virtual PlatformStatus probe(
        core::I2cAddress address, I2cTimeout timeout) = 0;

    /// Sends the bytes to the device at the address.
    [[nodiscard]] virtual PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        I2cTimeout timeout) = 0;

    /// Reads from the device at the address into the buffer. Returns the
    /// number of bytes read.
    [[nodiscard]] virtual PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        I2cTimeout timeout) = 0;

    /// Sends the request, then reads the reply. Returns the number of
    /// bytes in the reply.
    [[nodiscard]] virtual PlatformResult<core::Size<core::bytes>> writeRead(
        const I2cExchange& exchange) = 0;

protected:
    /// Only concrete buses are built; copying a bus would share the wires.
    II2cBus() = default;
    II2cBus(const II2cBus&) = delete;
    II2cBus& operator=(const II2cBus&) = delete;
};

}  // namespace platform
