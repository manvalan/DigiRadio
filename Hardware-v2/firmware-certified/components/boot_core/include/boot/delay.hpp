// uses-cert: stamp-file GOLD 3088-936B-53CB-88C1
/// @file
/// Interface that waits for real time to pass.
#pragma once

#include "core/quantity.hpp"

namespace boot {

/// Waits between two samples of the recovery button. The boot path never
/// reads a clock itself, so the sampling loop stays testable on the host.
// uses-cert: stamp GOLD 592E-ABF5-D919-B531
class IDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDelay() = default;

    /// Blocks for the given time.
    virtual void wait(core::Delay<core::ms> duration) = 0;
};

}  // namespace boot
