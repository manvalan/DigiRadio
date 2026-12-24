// uses-cert: stamp-file GOLD 432C-B259-6152-6738
/// @file
/// U3 without a filesystem: read by hand through its pads at the boot and
/// in the services loop, for the flash_u3 check. No SPI3 and no esp_flash.
#pragma once

#include "boot/periodic_compose.hpp"
#include "core/monotonic_clock.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "diag_board/u3_watch.hpp"
#include "listen_side.hpp"
#include "storage/u3_reader.hpp"
#include "storage_shell/idf_u3_bit_bang.hpp"

namespace firmware {

/// U3 of the board. Its tick keeps the verdict of flash_u3 true.
// uses-cert: stamp GOLD 3855-F12A-1AF7-6962
struct U3Side final : public core::IPeriodic {
    /// Looks at U3 and gives the check its verdict. Call it once, from the
    /// boot task, before the services task.
    void start(const core::IMonotonicClock& time);

    /// Watches U3.
    void tick(core::Instant<core::ms> now) override;

    /// The pads of U3.
    storage_shell::IdfU3BitBang pins;
    /// Status and ID, read only.
    storage::U3BitBangReader reader{pins};
    /// The flash_u3 check.
    diag::FlashU3Check check;
    /// Reads the ID again.
    diag::U3Watch watch{check, reader};
};

/// What the services task ticks, and U3 that is one of its steps.
// uses-cert: stamp GOLD 52BF-BED0-40A1-0D52
struct ServicesLoop {
    /// Builds the loop; starts nothing. The power side, the audio loop and
    /// the parts of the listening side must outlive it.
    ServicesLoop(core::IPeriodic& power, core::IPeriodic& audio,
                 const ListenSideParts& listen) noexcept;

    /// U3, read by hand.
    U3Side u3;
    /// The switch-on by listening, one of the steps.
    ListenSide listening;
    /// The steps of the loop, all ticked in order at every period. The list
    /// is written in the constructor: add a step there, as one more entry.
    boot::PeriodicList work;
};

}  // namespace firmware
