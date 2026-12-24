// uses-cert: stamp-file GOLD 9A06-2DA5-4E55-579B
/// @file
/// Port told when the time of a sleep is up.
#pragma once

#include "core/point.hpp"

namespace svc {

/// Switches the radio off at the end of a sleep.
// uses-cert: stamp GOLD 74AD-1B86-F2A8-569C
class ISleepEnd {
public:
    /// Lets the concrete switch-off release its resources.
    virtual ~ISleepEnd() = default;

    /// The time is up: asks the ordered switch-off and returns at once. The
    /// output is muted when this returns.
    virtual void sleepEnded(core::Instant<core::ms> now) = 0;
};

}  // namespace svc
