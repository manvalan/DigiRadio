// uses-cert: stamp-file GOLD 1625-1BFA-2B8B-87FC
/// @file
/// The rule of the board that nobody could reach.

#include "boot/no_access_path_policy.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 0AA2-F83F-B22A-02F1
NoAccessPathPolicy::NoAccessPathPolicy(core::Instant<core::ms> start) noexcept
    : since_(start)
{
}

// uses-cert: stamp GOLD A48F-D1DC-BE8B-A4F2
void NoAccessPathPolicy::observe(NetworkReach reach,
                                 const IStoredWaysIn& stored,
                                 core::Instant<core::ms> now)
{
    if (reach == NetworkReach::Online) {
        since_ = now;
        return;
    }
    if (now - since_ < kNoAccessPathSafeDelay) {
        return;
    }
    if (stored.look() == WaysIn::None) {
        verdict_ = NoAccessVerdict::GoToSafe;
        return;
    }
    // A way in: nothing to read again until another delay has passed.
    since_ = now;
}

// uses-cert: stamp GOLD D6A8-D3C9-57BD-EA2C
NoAccessVerdict NoAccessPathPolicy::verdict() const noexcept
{
    return verdict_;
}

}  // namespace boot
