// uses-cert: stamp-file GOLD 6C10-256C-0605-FD11
/// @file
/// U3 on SPI3 without a filesystem: the look of the boot, the hand-over to
/// esp_flash, the flash_u3 check and its watch in the services loop.
#pragma once

#include "boot/periodic_compose.hpp"
#include "core/monotonic_clock.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "diag_board/u3_watch.hpp"
#include "platform_shell/idf_spi_host_api.hpp"
#include "storage/late_u3_activity.hpp"
#include "storage/u3_boot_look.hpp"
#include "storage_shell/esp_flash_identity.hpp"
#include "storage_shell/external_flash_attach.hpp"
#include "storage_shell/idf_clock.hpp"
#include "storage_shell/idf_esp_flash_api.hpp"
#include "storage_shell/idf_u3_pads.hpp"
#include "storage_shell/idf_yield.hpp"

namespace firmware {

/// SPI3 and the one look at U3 of the boot.
// uses-cert: stamp GOLD 4643-13BF-C4A8-085D
struct U3Bus {
    /// Names the host and the pads; touches nothing.
    U3Bus() noexcept;

    /// The driver of SPI3.
    platform_shell::IdfSpiHostApi spi;
    /// The pads of U3.
    storage_shell::IdfU3Pads pads;
    /// Gives the processor away during the waits on U3.
    storage_shell::IdfYield yield;
    /// Measures those waits.
    storage_shell::IdfClock clock;
    /// The look, which leaves no raw device on the bus.
    storage::U3BootLook look;
};

/// U3 as esp_flash drives it, after the look.
// uses-cert: stamp GOLD C9F1-9A5C-2ED5-7BAF
struct U3Flash {
    /// The device of U3.
    storage_shell::IdfEspFlashApi api;
    /// Hands U3 over to esp_flash.
    storage_shell::ExternalFlashAttach attach{api};
    /// Whether a volume is erasing U3; a filesystem binds itself here.
    storage::LateU3Activity activity;
    /// The ID of U3, read again.
    storage_shell::EspFlashIdentity identity{api, activity};
};

/// U3 of the board. Its tick keeps the verdict of flash_u3 true.
// uses-cert: stamp GOLD E687-78D4-A5D5-53A2
struct U3Side final : public core::IPeriodic {
    /// Looks at U3, hands an accepted part to esp_flash and gives the check
    /// its verdict. Call it once, from the boot task, before the services
    /// task.
    void start(const core::IMonotonicClock& time);

    /// Watches U3.
    void tick(core::Instant<core::ms> now) override;

    /// SPI3 and the look.
    U3Bus bus;
    /// What reaches U3 after the look.
    U3Flash flash;
    /// The flash_u3 check.
    diag::FlashU3Check check;
    /// Reads the ID again; a filesystem gives itself with watchVolume().
    diag::U3Watch watch{check, flash.identity};
};

/// What the services task ticks, and U3 that is one of its steps.
// uses-cert: stamp GOLD B508-FF0C-66A4-82FF
struct ServicesLoop {
    /// Builds the loop; starts nothing. The power side and the audio loop
    /// must outlive it.
    ServicesLoop(core::IPeriodic& power, core::IPeriodic& audio) noexcept;

    /// U3 on SPI3.
    U3Side u3;
    /// The steps of the loop, all ticked in order at every period. The list
    /// is written in the constructor: add a step there, as one more entry.
    boot::PeriodicList work;
};

}  // namespace firmware
