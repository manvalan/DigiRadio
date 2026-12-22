// uses-cert: stamp-file GOLD 8169-CDAD-C796-01F3
/// @file
/// Interface of the I2C bus as the board drivers use it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/unit_ranges.hpp"
#include "platform/platform_error.hpp"

namespace platform {

/// Time limit of one I2C transfer.
// uses-cert: stamp GOLD 594F-F75E-6894-11F2
struct I2cTiming {
    /// Milliseconds the transfer may wait before it fails with Timeout.
    std::uint32_t timeoutMs;
};

/// One write followed by one read to the same device. The request goes
/// out first, then the reply is filled from the device.
// uses-cert: stamp GOLD 1517-F7DC-74C8-3AFD
struct I2cExchange {
    /// Address of the device on the bus.
    core::I2cAddress address;
    /// Bytes sent to the device, usually the register number first.
    std::span<const std::uint8_t> request;
    /// Buffer that receives the bytes the device answers with.
    std::span<std::uint8_t> reply;
    /// Time limit of the whole exchange.
    I2cTiming timing;
};

/// The I2C bus shared by the board drivers. Every call is one transfer.
// uses-cert: stamp GOLD 9B5C-65C1-F6D6-BF31
class II2cBus {
public:
    /// Lets the concrete bus release its resources.
    virtual ~II2cBus() = default;

    /// Asks the device at the address whether it answers. Ok means the
    /// device acknowledged; Nack means nothing is there.
    [[nodiscard]] virtual PlatformStatus probe(
        core::I2cAddress address, I2cTiming timing) = 0;

    /// Sends the bytes to the device at the address.
    [[nodiscard]] virtual PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        I2cTiming timing) = 0;

    /// Reads from the device at the address into the buffer. Returns the
    /// number of bytes read.
    [[nodiscard]] virtual PlatformResult<std::size_t> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        I2cTiming timing) = 0;

    /// Sends the request, then reads the reply. Returns the number of
    /// bytes in the reply.
    [[nodiscard]] virtual PlatformResult<std::size_t> writeRead(
        const I2cExchange& exchange) = 0;

protected:
    /// Only concrete buses are built; copying a bus would share the wires.
    II2cBus() = default;
    II2cBus(const II2cBus&) = delete;
    II2cBus& operator=(const II2cBus&) = delete;
};

}  // namespace platform
