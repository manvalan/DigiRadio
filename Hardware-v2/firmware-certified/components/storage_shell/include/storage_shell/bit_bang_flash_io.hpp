// uses-cert: stamp-file GOLD F72A-13E9-FA43-F0A3
/// @file
/// The transport of the filesystem to U3 on the pads driven by hand, the
/// only way that has read C8 40 18 on the boards.
#pragma once

#include <cstdint>
#include <span>

#include "core/monotonic_clock.hpp"
#include "storage/flash_io.hpp"
#include "storage/heartbeat.hpp"
#include "storage/u3_bit_bang.hpp"
#include "storage/u3_command.hpp"
#include "storage/u3_pad_lock.hpp"
#include "storage/yield.hpp"

namespace storage_shell {

/// What the transport works with. All must outlive it.
// uses-cert: stamp GOLD BECD-42AB-66F0-E2BE
struct BitBangFlashParts {
    /// The pads of U3.
    storage::IU3ReadPins& pins;
    /// The one owner of the pads.
    storage::U3PadLock& lock;
    /// The sign of life of the fs task, after every sector.
    storage::IHeartbeat& heartbeat;
    /// Gives the processor away while U3 is busy.
    storage::IYield& yield;
    /// Measures the waits.
    const core::IMonotonicClock& clock;
};

/// IFlashIo with 03, 06+02 and 06+20, a poll of 05 until U3 is idle and a
/// read back after every program and erase. The pads are taken under the
/// lock and let go after every call; a call that does not get them within
/// kPadLeaseWait answers Busy.
// uses-cert: stamp GOLD DD9D-D050-9D48-500A
class BitBangFlashIo final : public storage::IFlashIo {
public:
    /// Takes the parts without touching the pads.
    // uses-cert: stamp GOLD E9AA-6282-2D16-0E40
    explicit BitBangFlashIo(const BitBangFlashParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Reads in frames of kReadChunkBytes, with a beat after each.
    [[nodiscard]] platform::PlatformStatus read(
        storage::U3Address from, std::span<std::uint8_t> out) override;

    /// Write enable, page program, wait, read back.
    [[nodiscard]] platform::PlatformStatus program(
        storage::PageAddress at, std::span<const std::uint8_t> data) override;

    /// Write enable, sector erase, wait, read back erased.
    [[nodiscard]] platform::PlatformStatus eraseSector(
        storage::SectorAddress at) override;

    /// 9F, after U3 is idle.
    [[nodiscard]] platform::PlatformResult<storage::JedecId> identity()
        override;

private:
    /// The frames of one call, run with the pads held.
    [[nodiscard]] platform::PlatformStatus readHeld(
        storage::U3Address from, std::span<std::uint8_t> out);

    /// Write enable and a check that U3 took it.
    [[nodiscard]] platform::PlatformStatus enableWrite();

    /// Polls 05 until U3 is idle or the limit passes.
    [[nodiscard]] platform::PlatformStatus waitIdle(
        core::Delay<core::ms> limit);

    /// Programs a page with the pads held.
    [[nodiscard]] platform::PlatformStatus programHeld(
        storage::PageAddress at, std::span<const std::uint8_t> data);

    /// Erases a sector with the pads held.
    [[nodiscard]] platform::PlatformStatus eraseHeld(
        storage::SectorAddress at);

    /// Whether the bytes from the address on equal expected.
    [[nodiscard]] platform::PlatformStatus readBack(
        storage::U3Address from, std::span<const std::uint8_t> expected);

    BitBangFlashParts parts_;
};

}  // namespace storage_shell
