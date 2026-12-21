// uses-cert: stamp-file GOLD 53DD-AC5A-A9D6-A87E
/// @file
/// Driver of the 24AA025E64 I2C EEPROM, which also holds the EUI-64.
#pragma once

#include <bitset>
#include <cstdint>
#include <span>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "storage/eeprom24_constants.hpp"
#include "storage/eui64.hpp"
#include "storage/yield.hpp"

namespace storage {

/// One bit per page of the device, the lowest bit for the first page.
using EepromPageSet = std::bitset<kEepromPages>;

/// The pages that must be written so that the bytes from firstAddress on,
/// which now read as current, become wanted. Both spans have the same size
/// and the range lies inside the device.
[[nodiscard]] EepromPageSet changedPages(
    std::span<const std::uint8_t> current,
    std::span<const std::uint8_t> wanted,
    std::uint8_t firstAddress) noexcept;

/// The EEPROM at its board address. A write wears the cells, so only the
/// pages whose content differs are written.
// uses-cert: stamp GOLD 69C8-0EAA-AB7A-F8A5
class Eeprom24 {
public:
    /// What the driver works with. All must outlive the driver.
    // uses-cert: stamp GOLD 6FC3-F5CE-401C-ACD2
    struct Parts {
        /// The bus of the EEPROM.
        platform::II2cBus& bus;
        /// Measures the write cycle wait.
        IClock& clock;
        /// Gives the processor away while the EEPROM writes.
        IYield& yield;
    };

    /// Uses the parts without talking to the device yet.
    // uses-cert: stamp GOLD 2314-94E9-4EC6-53AD
    explicit Eeprom24(const Parts& parts) noexcept
        : bus_{parts.bus}, clock_{parts.clock}, yield_{parts.yield}
    {
    }

    /// Fills the whole of out from address on. An empty out or a range
    /// beyond the device fails with BadArgument, without bus traffic, and
    /// a short read with Driver. After a failure out holds no valid data.
    [[nodiscard]] platform::PlatformStatus read(
        std::uint8_t address, std::span<std::uint8_t> out);

    /// The factory EUI-64. A blank read fails with BadArgument.
    [[nodiscard]] platform::PlatformResult<Eui64> readEui64();

    /// Makes the bytes from address on equal to wanted: reads them, writes
    /// the pages that differ and reads them back. Empty data or a range
    /// that leaves the writable half fails with BadArgument, without bus
    /// traffic. A read back that differs fails with Driver and a write
    /// cycle that does not end with Timeout. After a failure some pages
    /// may already hold the new bytes.
    [[nodiscard]] platform::PlatformStatus writeIfDifferent(
        std::uint8_t address, std::span<const std::uint8_t> wanted);

private:
    /// Writes the part of wanted that lies in each changed page.
    [[nodiscard]] platform::PlatformStatus writePages(
        std::uint8_t address, std::span<const std::uint8_t> wanted,
        const EepromPageSet& changed);

    /// One write inside a page, then the wait for its end.
    [[nodiscard]] platform::PlatformStatus writePage(
        std::uint8_t address, std::span<const std::uint8_t> data);

    /// Polls for the acknowledge, yielding between polls. The device does
    /// not answer while it writes.
    [[nodiscard]] platform::PlatformStatus waitWritten();

    /// Reads back and compares. A difference fails with Driver.
    [[nodiscard]] platform::PlatformStatus verify(
        std::uint8_t address, std::span<const std::uint8_t> wanted);

    platform::II2cBus& bus_;
    IClock& clock_;
    IYield& yield_;
};

}  // namespace storage
