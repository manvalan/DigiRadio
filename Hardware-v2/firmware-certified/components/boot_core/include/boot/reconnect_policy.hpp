// uses-cert: stamp-file GOLD 96F9-2366-58B8-50D0
/// @file
/// Growing and capped wait between two Wi-Fi reconnection attempts.
#pragma once

#include "core/quantity.hpp"

namespace boot {

/// Decides how long to wait before the next reconnection attempt. The first
/// wait is the base delay; every failure lengthens it by the growth factor
/// up to the cap; a success starts again from the base delay.
// uses-cert: stamp GOLD 3AFB-AD7F-30DE-53EC
class ReconnectPolicy {
public:
    /// Starts with the base delay, before any failure.
    ReconnectPolicy() noexcept;

    /// Time to wait before the next attempt. A query only.
    [[nodiscard]] core::Delay<core::ms> nextDelay() const noexcept;

    /// Records a failed attempt, which lengthens the next wait.
    void recordFailure() noexcept;

    /// Records a successful connection, which restarts the waits.
    void recordSuccess() noexcept;

private:
    core::Delay<core::ms> delay_;
};

}  // namespace boot
