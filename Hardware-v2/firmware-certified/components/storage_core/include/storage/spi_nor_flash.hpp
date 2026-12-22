// uses-cert: stamp-file GOLD D532-F9AF-C2FB-87F3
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

/// What the flash must hold after a program or erase: repeats copies of
/// pattern, one after the other, from address on.
// uses-cert: stamp GOLD B879-ED09-6959-5DB4
struct ExpectedContent {
    /// First byte written.
    std::uint32_t address;
    /// At most a page.
    std::span<const std::uint8_t> pattern;
    /// Copies of the pattern.
    std::size_t repeats;
};

/// SPI NOR flash on a full duplex SPI device: the reply byte at a position
/// is clocked in while the command byte at that position is clocked out.
/// Read, program and erase fail with BadArgument, without any SPI traffic,
/// until identify has accepted the part, and for addresses beyond its
/// size. A program or erase is answered OK only after its content has been
/// read back. One that fails on the bus, times out or reads back wrong
/// leaves the device unidentified, because the flash may still be busy or
/// is not to be trusted. A flash that does not enable writing fails with
/// WriteProtected, gets no command and stays identified.
// uses-cert: stamp GOLD A4DD-A449-DF49-D50F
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

    /// Programs data, waits for the end and reads it back. Programming only
    /// turns bits from 1 to 0, so data that needs a 0 turned into 1 reads
    /// back different and fails with Driver. Empty data or data that
    /// crosses a page boundary fail with BadArgument. A page write takes up
    /// to about 10 ms with HZ 100, because the wait yields one tick; that
    /// is accepted, as writes are rare and never in the audio path.
    [[nodiscard]] platform::PlatformStatus programPage(
        std::uint32_t address, std::span<const std::uint8_t> data);

    /// Erases the sector that starts at address, waits for the end and reads
    /// it back a page at a time. A byte that is not erased fails with
    /// Driver. An address that is not sector aligned fails with
    /// BadArgument.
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

    /// Write enable, checked in the status register, then the command, the
    /// wait for the end and the read-back.
    [[nodiscard]] platform::PlatformStatus runWrite(
        std::span<const std::uint8_t> command, std::uint32_t timeoutMs,
        const ExpectedContent& expected);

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
