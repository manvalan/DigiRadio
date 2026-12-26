// uses-cert: stamp-file GOLD 51CC-3F46-0BE2-2F4F
/// @file
/// A hold of the sound that may be taken before its gate exists.

#include "composition/late_sound_hold.hpp"

namespace composition {

/// The target is stored before the request is read, and hold() does the
/// reverse, so a hold taken meanwhile is seen by one of the two.
// uses-cert: stamp GOLD 8938-3B23-4356-0363
void LateSoundHold::attach(svc::ISoundHold& target) noexcept
{
    target_.store(&target);
    if (wanted_.load()) {
        target.hold();
    }
}

// uses-cert: stamp GOLD 4A0C-141F-FF84-BD33
void LateSoundHold::hold() noexcept
{
    wanted_.store(true);
    if (svc::ISoundHold* target = target_.load()) {
        target->hold();
    }
}

// uses-cert: stamp GOLD A8EE-519C-5B47-B4B3
void LateSoundHold::release() noexcept
{
    wanted_.store(false);
    if (svc::ISoundHold* target = target_.load()) {
        target->release();
    }
}

}  // namespace composition
