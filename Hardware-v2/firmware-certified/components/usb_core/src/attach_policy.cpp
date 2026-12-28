// uses-cert: stamp-file GOLD 1EE7-6AAF-590F-23C1
/// @file
/// The table of the attach policy.
#include "usb/attach_policy.hpp"

namespace usb {

namespace {

/// With a cable: install at the first one, then connect once.
// uses-cert: stamp GOLD 16D1-472A-0488-FD73
AttachAction withCable(LinkState link) noexcept
{
    switch (link) {
    case LinkState::Off:
        return AttachAction::Install;
    case LinkState::Installed:
        return AttachAction::Connect;
    case LinkState::Connected:
    case LinkState::Mounted:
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

// uses-cert: stamp GOLD 4BF3-037D-72B1-D7C8
AttachAction AttachPolicy::next(CableState cable,
                                LinkState link) const noexcept
{
    switch (cable) {
    case CableState::Present:
        return withCable(link);
    case CableState::Absent:
        return withoutCable(link);
    case CableState::Unknown:
        break;
    }
    return AttachAction::Keep;
}

}  // namespace usb
