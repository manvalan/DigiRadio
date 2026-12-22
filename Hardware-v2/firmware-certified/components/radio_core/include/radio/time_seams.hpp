// uses-cert: stamp-file GOLD D277-1E52-B87F-A08A
/// @file
/// Time as the radio code sees it, injected so that the waits run on the
/// build machine.
#pragma once

#include "core/monotonic_clock.hpp"
#include "core/quantity.hpp"

namespace radio {

/// Pause of the calling task.
// uses-cert: stamp GOLD 4153-FE8F-F1C5-1F70
class IDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDelay() = default;

    /// Returns after at least the duration.
    virtual void wait(core::Delay<core::ms> duration) = 0;
};

}  // namespace radio
