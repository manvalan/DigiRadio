// uses-cert: stamp-file GOLD 4504-E4F1-DC11-50F0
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

/// What the driver knows of the device it talks to.
// uses-cert: stamp GOLD 5084-30DF-7B45-9159
struct FlashIdentity {
    /// The accepted part; nothing while the device is unidentified.
    std::optional<FlashPart> part;
    /// ID bytes of the last answer; nothing when none came.
    std::optional<JedecId> readId;
};

/// SPI NOR flash on a full duplex SPI device: the reply byte at a position
/// is clocked in while the command byte at that position is clocked out.
/// Read, program and erase fail with BadArgument, without any SPI traffic,
/// until identify has accepted the part, and for addresses beyond its
/// size. A program or erase that fails on the bus or times out leaves the
/// device unidentified, because the flash may still be busy.
// uses-cert: stamp GOLD E47C-97BD-2EC2-ADDF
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

    /// What the last identify found: the accepted part, or nothing while
    /// the device is unidentified, and the ID bytes of the last answer,
    /// accepted or not, for the diagnostic. No ID before the first answer
    /// or after a failed exchange, so a missing read never looks real.
    // uses-cert: stamp GOLD BA49-EF41-F8A1-9C4C
    [[nodiscard]] FlashIdentity identity() const noexcept
    {
        return {.part = part_, .readId = lastReadId_};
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
    std::optional<JedecId> lastReadId_;
};

}  // namespace storage
