// uses-cert: stamp-file GOLD 248B-951A-2237-0D6D
/// @file
/// Driver of one SPI NOR flash that is used only after its JEDEC ID has
/// been read and accepted.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "platform/platform_error.hpp"
#include "platform/spi_device.hpp"
#include "storage/jedec_id.hpp"
#include "storage/spi_nor_constants.hpp"
#include "storage/yield.hpp"

namespace storage {

/// SPI NOR flash on a full duplex SPI device: the reply byte at a position
/// is clocked in while the command byte at that position is clocked out.
/// Read, program and erase fail with BadArgument, without any SPI traffic,
/// until identify has accepted the part, and for addresses beyond its
/// size. A program or erase that fails on the bus or times out leaves the
/// device unidentified, because the flash may still be busy.
// uses-cert: stamp GOLD A8D2-A9CB-44F7-3FFF
class SpiNorFlash {
public:
    /// What the driver works with. All must outlive the driver.
    // uses-cert: stamp GOLD A46E-5B8D-5810-A83F
    struct Parts {
        /// The flash on its bus.
        platform::ISpiDevice& spi;
        /// Gives the processor away while the flash is busy.
        IYield& yield;
        /// Measures the wait.
        IClock& clock;
    };

    /// Uses the parts without talking to the flash yet.
    // uses-cert: stamp GOLD 80DF-64BB-A5C3-BF46
    explicit SpiNorFlash(const Parts& parts) noexcept
        : spi_{parts.spi}, yield_{parts.yield}, clock_{parts.clock}
    {
    }

    /// Reads the JEDEC ID and keeps the part only when it is in accepted.
    /// No answer fails with Nack, an unknown or not accepted part with
    /// BadArgument. Any failure leaves the device unidentified.
    [[nodiscard]] platform::PlatformStatus identify(
        std::span<const FlashPart> accepted);

    /// The accepted part, or nothing while the device is unidentified.
    // uses-cert: stamp GOLD A5F9-5D58-ADEE-5D0F
    [[nodiscard]] std::optional<FlashPart> part() const noexcept
    {
        return part_;
    }

    /// Fills out from address on and returns the number of bytes read.
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint32_t address, std::span<std::uint8_t> out);

    /// Programs data, which can only turn bits from 1 to 0, and waits for
    /// the end. Empty data or data that crosses a page boundary fail with
    /// BadArgument.
    [[nodiscard]] platform::PlatformStatus programPage(
        std::uint32_t address, std::span<const std::uint8_t> data);

    /// Erases the sector that starts at address and waits for the end. An
    /// address that is not sector aligned fails with BadArgument.
    [[nodiscard]] platform::PlatformStatus eraseSector(
        std::uint32_t address);

private:
    /// True when an identified part holds length bytes from address on.
    [[nodiscard]] bool holds(std::uint32_t address, std::size_t length) const;

    /// One frame. A short reply fails with Driver.
    [[nodiscard]] platform::PlatformStatus exchange(
        std::span<const std::uint8_t> out, std::span<std::uint8_t> in);

    /// One read command of at most a page.
    [[nodiscard]] platform::PlatformStatus readChunk(
        std::uint32_t address, std::span<std::uint8_t> out);

    /// Write enable, then the command, then the wait for the end.
    [[nodiscard]] platform::PlatformStatus runWrite(
        std::span<const std::uint8_t> command, std::uint32_t timeoutMs);

    /// Polls the status register, yielding between polls, until the flash
    /// is idle. Fails with Timeout once timeoutMs have passed.
    [[nodiscard]] platform::PlatformStatus waitReady(std::uint32_t timeoutMs);

    /// Status register 1.
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readStatus();

    platform::ISpiDevice& spi_;
    IYield& yield_;
    IClock& clock_;
    std::optional<FlashPart> part_;
};

}  // namespace storage
