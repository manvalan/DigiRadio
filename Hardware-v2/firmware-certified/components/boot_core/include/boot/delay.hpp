// uses-cert: stamp-file GOLD 7BCB-BCE5-B385-4A9C
/// @file
/// Interface that waits for real time to pass.
#pragma once

#include "core/quantity.hpp"

namespace boot {

/// Waits between two samples of the recovery button. The boot path never
/// reads a clock itself, so the sampling loop stays testable on the host.
// uses-cert: stamp GOLD F6CE-4057-0CAE-A51A
class IDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDelay() = default;

    /// Blocks for the given time.
    virtual void wait(core::Delay<core::ms> duration) = 0;
};

}  // namespace boot
