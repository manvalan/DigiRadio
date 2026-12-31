// uses-cert: stamp-file GOLD 06D1-6684-27CA-AEC1
/// @file
/// The link driven by the attach policy, and its exit before a reset.
#include "usb/link_keeper.hpp"

#include "usb/attach_policy.hpp"
#include "usb/usb_constants.hpp"

namespace usb {

// uses-cert: stamp GOLD EBB1-7683-36FA-E9D1
LinkKeeper::LinkKeeper(IUsbLink& link, boot::IDelay& delay) noexcept
    : link_(link), delay_(delay)
{
}

// uses-cert: stamp GOLD 7CE7-E32C-6E79-A54A
void LinkKeeper::follow(CableState cable)
{
    const std::lock_guard lock{mutex_};
    if (!left_) {
        apply(AttachPolicy{}.next(cable, state_));
    }
}

/// The wait comes only after a disconnect the host has not seen yet.
// uses-cert: stamp GOLD 2A34-FF26-61FC-F065
void LinkKeeper::leave()
{
    const std::lock_guard lock{mutex_};
    const LinkState was = left_ ? LinkState::Off : state_;
    left_ = true;
    if (was == LinkState::Connected) {
        link_.disconnect();
        delay_.wait(kUsbDetachBeforeReset);
    } else if (was != LinkState::Installed) {
        return;
    }
    link_.uninstall();
    state_ = LinkState::Off;
}

// uses-cert: stamp GOLD 4747-6E67-AAE7-EBA4
LinkState LinkKeeper::state() const
{
    const std::lock_guard lock{mutex_};
    return stateHeld();
}

// uses-cert: stamp GOLD 564A-69B0-834A-7FC3
std::optional<UsbSpeed> LinkKeeper::speed() const
{
    const std::lock_guard lock{mutex_};
    if (stateHeld() != LinkState::Mounted) {
        return std::nullopt;
    }
    return link_.speed();
}

// uses-cert: stamp GOLD DBEC-B50A-219A-7B7F
LinkState LinkKeeper::stateHeld() const
{
    const bool mounted = state_ == LinkState::Connected && link_.mounted();
    return mounted ? LinkState::Mounted : state_;
}

/// The stack connects as it installs: an install that works leaves the
/// link connected.
// uses-cert: stamp GOLD 3CF4-B2B9-C988-D2B9
void LinkKeeper::apply(AttachAction action)
{
    switch (action) {
    case AttachAction::Install:
        state_ = link_.install() == InstallResult::Installed
                     ? LinkState::Connected
                     : LinkState::Failed;
        break;
    case AttachAction::Connect:
        link_.connect();
        state_ = LinkState::Connected;
        break;
    case AttachAction::Disconnect:
        link_.disconnect();
        state_ = LinkState::Installed;
        break;
    case AttachAction::Keep:
        break;
    }
}

}  // namespace usb
