// uses-cert: stamp-file GOLD 0F94-204F-CAFA-B138
/// @file
/// The link taken away from the host before every esp_restart().
#pragma once

#include <atomic>
#include <expected>

#include "boot/boot_error.hpp"
#include "usb/link_keeper.hpp"

namespace usb_shell {

/// Registers a shutdown handler of ESP-IDF that makes the link leave
/// (disconnect, 1.5 s, PHY off) before the chip resets: the restart after
/// an OTA, /api/reboot, the switch to the safe image and the rollback all
/// go through esp_restart(), which runs the handlers on the task that
/// restarts. The ROM download resets by itself and leaves in its own
/// sequence (QuietDownload).
// uses-cert: stamp GOLD 2424-6B1A-6596-3873
class UsbResetGuard final {
public:
    /// The keeper must outlive every restart, that is the whole run.
    explicit UsbResetGuard(usb::LinkKeeper& keeper) noexcept;

    /// Registers the handler, once.
    [[nodiscard]] std::expected<void, boot::BootError> arm();

private:
    /// Called by esp_restart() on the task that restarts, before the
    /// reset. The handler has no context: the keeper is one pointer of
    /// this class, set by arm(), as IdfSntpApi keeps its listener.
    static void leaveBeforeRestart();

    static std::atomic<usb::LinkKeeper*> guarded_;
    usb::LinkKeeper& keeper_;
};

}  // namespace usb_shell
