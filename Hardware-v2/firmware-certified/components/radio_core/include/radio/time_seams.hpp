// uses-cert: stamp-file GOLD BC3C-1F8D-F0D3-4BA0
/// @file
/// Time as the radio code sees it, injected so that the waits run on the
/// build machine.
#pragma once

#include "core/monotonic_clock.hpp"
#include "core/quantity.hpp"

namespace radio {

/// Pause of the calling task.
// uses-cert: stamp GOLD F38B-4E33-750E-3E6E
class IDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDelay() = default;

    /// Returns after at least the duration.
    virtual void wait(core::Delay<core::ms> duration) = 0;
};

}  // namespace radio
