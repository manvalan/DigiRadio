// uses-cert: stamp-file GOLD 6933-8A9D-9693-4264
/// @file
/// The gate of a search.

#include "radio/hunt_gate.hpp"

#include <algorithm>

#include "radio/follow_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 640F-8EF9-76AD-69EA
HuntGate::HuntGate(const HuntTimes& times) noexcept : times_(times) {}

// uses-cert: stamp GOLD 94C0-4E68-2952-7E34
void HuntGate::observe(SignalCondition condition) noexcept
{
    weak_ = condition == SignalCondition::Weak
                ? std::min(weak_ + 1, kWeakObservations)
                : 0;
}

// uses-cert: stamp GOLD 826E-0245-2084-F33A
HuntNeed HuntGate::need(core::Instant<core::ms> now) const noexcept
{
    const bool settled = now - since_ >= times_.settle;
    const bool rested = !lastHunt_ || now - *lastHunt_ >= times_.cooldown;
    return weak_ == kWeakObservations && settled && rested
               ? HuntNeed::Hunt
               : HuntNeed::None;
}

// uses-cert: stamp GOLD 29F2-6413-DA36-C6BF
void HuntGate::stationChanged(core::Instant<core::ms> now) noexcept
{
    since_ = now;
    weak_ = 0;
}

// uses-cert: stamp GOLD 4385-68EE-A691-0073
void HuntGate::hunted(core::Instant<core::ms> now) noexcept
{
    lastHunt_ = now;
    weak_ = 0;
}

}  // namespace radio
