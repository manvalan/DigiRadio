// uses-cert: stamp-file GOLD 7720-FC29-08D9-C3CC
/// @file
/// The rule of the board that nobody could reach.

#include "boot/no_access_path_policy.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 3E65-C265-528F-4EC0
NoAccessPathPolicy::NoAccessPathPolicy(core::Instant<core::ms> start) noexcept
    : since_(start)
{
}

// uses-cert: stamp GOLD 475B-40EC-5A9D-175F
void NoAccessPathPolicy::observe(NetworkReach reach, ImageTrust trust,
                                 const IStoredWaysIn& stored,
                                 core::Instant<core::ms> now)
{
    if (trust == ImageTrust::Confirmed) {
        verdict_ = NoAccessVerdict::Stay;
        return;
    }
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

// uses-cert: stamp GOLD 439E-3C52-EB9A-3FD2
NoAccessVerdict NoAccessPathPolicy::verdict() const noexcept
{
    return verdict_;
}

}  // namespace boot
