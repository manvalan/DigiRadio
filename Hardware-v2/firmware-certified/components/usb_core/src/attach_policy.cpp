// uses-cert: stamp-file GOLD A761-D932-6C86-39E0
/// @file
/// The table of the attach policy.
#include "usb/attach_policy.hpp"

namespace usb {

namespace {

/// With a cable: install at the first one, then connect once; a failed
/// install is not tried again.
// uses-cert: stamp GOLD 61BA-8CFD-CBF7-F311
AttachAction withCable(LinkState link) noexcept
{
    switch (link) {
    case LinkState::Off:
        return AttachAction::Install;
    case LinkState::Installed:
        return AttachAction::Connect;
    case LinkState::Connected:
    case LinkState::Mounted:
    case LinkState::Failed:
        break;
    }
    return AttachAction::Keep;
}

/// Without a cable: a link that shows itself to a host lets go; the stack
/// stays installed.
// uses-cert: stamp GOLD 53DC-8EE9-011F-7AC9
AttachAction withoutCable(LinkState link) noexcept
{
    const bool shown =
        link == LinkState::Connected || link == LinkState::Mounted;
    return shown ? AttachAction::Disconnect : AttachAction::Keep;
}

}  // namespace

// uses-cert: stamp GOLD 0BC6-6181-7B7C-D73D
AttachAction AttachPolicy::next(CableState cable,
                                LinkState link) const noexcept
{
    // Unread is taken as a cable: without the charger the cable powers
    // the radio.
    return cable == CableState::Absent ? withoutCable(link)
                                       : withCable(link);
}

}  // namespace usb
