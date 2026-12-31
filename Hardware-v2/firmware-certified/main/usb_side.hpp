// uses-cert: stamp-file GOLD 6DF6-55DD-F16E-F421
/// @file
/// The USB on OTG (elementi/usb-otg.md): the serial port, the link, the
/// ROM download and the USB task.
#pragma once

#include <string>

#include "boot/delay.hpp"
#include "boot/reject_restart.hpp"
#include "boot/run_condition.hpp"
#include "boot/wifi_roaming.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "core/monotonic_clock.hpp"
#include "power/power_status_cell.hpp"
#include "usb/busy_flash_gate.hpp"
#include "usb/deferred_download.hpp"
#include "usb/link_keeper.hpp"
#include "usb/quiet_download.hpp"
#include "usb/serial_session.hpp"
#include "usb/usb_health.hpp"
#include "usb/usb_upkeep.hpp"
#include "usb_shell/cdc_serial.hpp"
#include "usb_shell/rom_download_reboot.hpp"
#include "usb_shell/tiny_usb_link.hpp"
#include "usb_shell/usb_reset_guard.hpp"
#include "usb_shell/usb_task.hpp"

namespace firmware {

/// What the USB side is built over. All of it outlives the side.
// uses-cert: stamp GOLD D8ED-D4C1-5C0F-993C
struct UsbSideParts {
    /// Whether the flash is being written: no download meanwhile.
    const boot::IOtaState& busy;
    /// Uptime of the board, task seam and waits.
    const core::IMonotonicClock& clock;
    /// The waits of the task and of the exit of the link.
    boot::IDelay& delay;
    /// Mute and analog off before the download.
    boot::IRestartQuiet& quiet;
    /// The last round of the power task: the cable.
    const power::PowerStatusCell& power;
    /// The section "usb" of the health card.
    usb::UsbHealth& health;
};

/// The serial port: its gate, its answers and the session over them.
// uses-cert: stamp GOLD 51E1-7EF7-5470-6921
struct UsbSerialSide {
    /// Builds the session; the answer to "hello" is read once here.
    UsbSerialSide(const boot::IOtaState& busy,
                  const core::IMonotonicClock& clock);

    /// No download while the flash is written.
    usb::BusyFlashGate gate;
    /// The download asked by the port, made by the USB task.
    usb::DeferredDownload asked;
    /// The answers, on the CDC port.
    usb_shell::CdcSerialOut out;
    /// The answer to "hello".
    std::string hello;
    /// Lines, DTR and RTS.
    usb::SerialSession session;
    /// What the callbacks of the port deliver to.
    usb_shell::CdcBinding binding;
};

/// The link, its keeper and the guard that takes it away before a reset.
// uses-cert: stamp GOLD 2604-4064-F656-98EB
struct UsbLinkSide {
    /// Builds them over the binding of the port and the delay.
    UsbLinkSide(const usb_shell::CdcBinding& binding,
                boot::IDelay& delay) noexcept;

    /// esp_tinyusb at high speed.
    usb_shell::TinyUsbLink link;
    /// The attach policy and the exit before a reset.
    usb::LinkKeeper keeper;
    /// The shutdown handler of esp_restart().
    usb_shell::UsbResetGuard guard;
};

/// The restart into the ROM download and the quiet sequence before it.
// uses-cert: stamp GOLD 85B3-B9D1-AF92-C945
struct UsbDownloadSide {
    /// Builds the sequence over the quiet of the board and the keeper.
    UsbDownloadSide(boot::IRestartQuiet& quiet,
                    usb::LinkKeeper& keeper) noexcept;

    /// FORCE_DOWNLOAD_BOOT and the reset.
    usb_shell::RomDownloadReboot rom;
    /// Mute, analog off, link away, ROM.
    usb::QuietDownload sequence;
};

/// The whole USB side: built at once, started by start() at the end of
/// the boot, never in minimal mode.
// uses-cert: stamp GOLD 7D53-2227-E7B6-7270
struct UsbSide {
    /// Builds every part; starts nothing.
    UsbSide(const UsbSideParts& parts, boot_shell::IEspTaskApi& tasks,
            const boot::IRunCondition& run);

    /// Arms the guard of the restarts, then starts the USB task.
    void start();

    /// The serial port.
    UsbSerialSide serial;
    /// The link.
    UsbLinkSide link;
    /// The ROM download.
    UsbDownloadSide download;
    /// The round of the USB task.
    usb::UsbUpkeep upkeep;
    /// The USB task.
    usb_shell::UsbTask task;
};

}  // namespace firmware
