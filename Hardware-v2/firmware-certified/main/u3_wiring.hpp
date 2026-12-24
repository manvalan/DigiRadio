// uses-cert: stamp-file GOLD ADE9-A8A8-5287-7DFC
/// @file
/// U3 read and written through its pads by hand: the look at the boot, the
/// transport of the filesystem and the watch of flash_u3. No SPI3 and no
/// esp_flash.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "core/periodic.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "diag_board/u3_watch.hpp"
#include "storage/flash_io_identity.hpp"
#include "storage/u3_boot_look.hpp"
#include "storage/u3_pad_lock.hpp"
#include "storage/u3_reader.hpp"
#include "storage_shell/bit_bang_flash_io.hpp"
#include "storage_shell/idf_u3_bit_bang.hpp"
#include "storage_shell/idf_yield.hpp"
#include "storage_shell/monitor_heartbeat.hpp"

namespace firmware {

struct Link;

/// The one transport of U3 after the boot, under the lock of its pads.
// uses-cert: stamp GOLD 529C-35B2-BB5F-CDBA
struct U3Transport {
    /// The transport beats the fs task in the monitor of the link; the pads
    /// and the link must outlive it.
    U3Transport(storage::IU3ReadPins& pins, Link& link) noexcept;

    /// The one owner of the pads.
    storage::U3PadLock lock;
    /// Gives the processor away while U3 is busy.
    storage_shell::IdfYield yield;
    /// The sign of life of the fs task.
    storage_shell::MonitorHeartbeat heart;
    /// Reads, programs and erases with a read back.
    storage_shell::BitBangFlashIo io;
};

/// U3 of the board. Its tick keeps the verdict of flash_u3 true.
// uses-cert: stamp GOLD F093-10E3-8C92-5C59
struct U3Side final : public core::IPeriodic {
    /// Builds the pads and the transport; touches nothing.
    explicit U3Side(Link& link) noexcept;

    /// Looks at U3, keeps what it found and gives the check its verdict.
    /// Call it once, from the boot task, before the services task.
    void start(const core::IMonotonicClock& time);

    /// Watches U3.
    void tick(core::Instant<core::ms> now) override;

    /// The pads of U3.
    storage_shell::IdfU3BitBang pins;
    /// The look of the boot: recovery, status and ID, read only.
    storage::U3BitBangReader reader{pins};
    /// The transport that the filesystem and the watch share.
    U3Transport transport;
    /// The ID for the watch, through the transport and its lock.
    storage::FlashIoIdentity identity{transport.io};
    /// The flash_u3 check.
    diag::FlashU3Check check;
    /// Reads the ID again.
    diag::U3Watch watch{check, identity};
    /// What the look of the boot found, once start() ran.
    std::optional<storage::U3Look> found;
};

}  // namespace firmware
