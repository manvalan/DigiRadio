// uses-cert: stamp-file GOLD 71C3-D74C-CA3A-B24E
/// @file
/// The link as the cable wants it, and its clean exit before a reset.
#pragma once

#include <mutex>
#include <optional>

#include "boot/delay.hpp"
#include "usb/i_usb_link.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// Drives the link with the attach policy, one reading of the cable at a
/// time, and takes it away before any restart of the chip so that the
/// host never sees a ghost device (lesson N6 b, d). follow() runs in the
/// USB task, leave() in the task that restarts: every call holds the lock.
// uses-cert: stamp GOLD CC97-67A2-EAA9-2D2D
class LinkKeeper {
public:
    /// The link and the delay must outlive the keeper.
    LinkKeeper(IUsbLink& link, boot::IDelay& delay) noexcept;

    /// Takes the step of the attach policy for the cable read; nothing
    /// once the link has left.
    void follow(CableState cable);

    /// Once, before a restart of the chip: disconnects, waits
    /// kUsbDetachBeforeReset so that the host sees the device leave, then
    /// uninstalls (PHY off). Then the link stays off.
    void leave();

    /// The link as it is: Mounted while connected and configured.
    [[nodiscard]] LinkState state() const;

    /// The speed the host negotiated; nothing while not mounted.
    [[nodiscard]] std::optional<UsbSpeed> speed() const;

private:
    /// The state, under the lock already held.
    [[nodiscard]] LinkState stateHeld() const;

    /// Acts on the link, under the lock already held.
    void apply(AttachAction action);

    IUsbLink& link_;
    boot::IDelay& delay_;
    mutable std::mutex mutex_;
    LinkState state_ = LinkState::Off;
    bool left_ = false;
};

}  // namespace usb
