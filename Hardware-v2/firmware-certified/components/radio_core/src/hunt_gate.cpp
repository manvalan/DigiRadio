// uses-cert: stamp-file GOLD 4F7A-4666-F5DD-FAB6
/// @file
/// The gate of a search.

#include "radio/hunt_gate.hpp"

#include <algorithm>

#include "radio/follow_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD A9FF-AC17-E1AB-018E
HuntGate::HuntGate(const HuntTimes& times) noexcept : times_(times) {}

// uses-cert: stamp GOLD F96E-97C1-F4BE-8619
void HuntGate::observe(SignalCondition condition) noexcept
{
    weak_ = condition == SignalCondition::Weak
                ? std::min(weak_ + 1, kWeakObservations)
                : 0;
}

// uses-cert: stamp GOLD 6F92-13F7-CA1A-BAC7
HuntNeed HuntGate::need(core::Instant<core::ms> now) const noexcept
{
    const bool settled = now - since_ >= times_.settle;
    const bool rested = !lastHunt_ || now - *lastHunt_ >= times_.cooldown;
    return weak_ == kWeakObservations && settled && rested
               ? HuntNeed::Hunt
               : HuntNeed::None;
}

// uses-cert: stamp GOLD FD2D-1EF8-2654-998C
void HuntGate::stationChanged(core::Instant<core::ms> now) noexcept
{
    since_ = now;
    weak_ = 0;
}

// uses-cert: stamp GOLD B251-168A-DB80-FCFF
void HuntGate::hunted(core::Instant<core::ms> now) noexcept
{
    lastHunt_ = now;
    weak_ = 0;
}

}  // namespace radio
