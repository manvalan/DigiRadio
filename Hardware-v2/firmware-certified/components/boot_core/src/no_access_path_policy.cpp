// uses-cert: stamp-file GOLD 3C70-89E2-3955-B207
/// @file
/// The rule of the board that nobody could reach.

#include "boot/no_access_path_policy.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD F5D4-B027-3A07-DF9D
NoAccessPathPolicy::NoAccessPathPolicy(core::Instant<core::ms> start) noexcept
    : since_(start)
{
}

// uses-cert: stamp GOLD AAD5-CA35-E477-7726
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

// uses-cert: stamp GOLD 05EA-4B05-AA90-D322
NoAccessVerdict NoAccessPathPolicy::verdict() const noexcept
{
    return verdict_;
}

}  // namespace boot
