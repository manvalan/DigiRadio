// uses-cert: stamp-file GOLD A821-7301-1855-4D61
/// @file
/// Stability of the network: the age of the link and its recent losses.

#include "ble_maint/link_stability.hpp"

#include "ble_maint/ble_window_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 6545-C16D-9BF5-5B4E
void LinkStability::observe(LinkState link, core::Instant<core::ms> at)
{
    if (link_ == link) {
        return;
    }
    if (link_ == LinkState::Up) {
        noteDrop(at);
    }
    link_ = link;
    since_ = at;
}

/// A loss that makes kBleUnstableDrops within the window starts the hold
/// again.
// uses-cert: stamp GOLD 3B9D-684A-C93F-8F52
void LinkStability::noteDrop(core::Instant<core::ms> at)
{
    drops_.note(at);
    if (drops_.countWithin(kBleUnstableWindow, at) >= kBleUnstableDrops) {
        lastUnstable_ = at;
    }
}

// uses-cert: stamp GOLD F79C-68F3-0B8C-5752
NetworkHealth LinkStability::healthAt(core::Instant<core::ms> now) const
{
    const core::Delay<core::ms> held = now - since_;
    const bool up = link_ == LinkState::Up;
    if (!up && held >= kBleOpenAfterDown) {
        return NetworkHealth::Down;
    }
    if (unstableAt(now)) {
        return NetworkHealth::Unstable;
    }
    if (up && held >= kBleCloseAfterStable) {
        return NetworkHealth::Stable;
    }
    return NetworkHealth::Settling;
}

// uses-cert: stamp GOLD 3007-7335-F5DA-D6B3
bool LinkStability::unstableAt(core::Instant<core::ms> now) const
{
    return lastUnstable_ && now - *lastUnstable_ < kBleUnstableHold;
}

}  // namespace ble_maint
