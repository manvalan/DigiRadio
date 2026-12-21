// uses-cert: stamp-file GOLD FF34-12C9-342C-0289
/// @file
/// Interface that waits for real time to pass.
#pragma once

#include <cstdint>

namespace boot {

/// Waits between two samples of the recovery button. The boot path never
/// reads a clock itself, so the sampling loop stays testable on the host.
// uses-cert: stamp GOLD F857-B3FF-39C9-6531
class IDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDelay() = default;

    /// Blocks for the given number of milliseconds.
    virtual void waitMs(std::uint32_t milliseconds) = 0;
};

}  // namespace boot
