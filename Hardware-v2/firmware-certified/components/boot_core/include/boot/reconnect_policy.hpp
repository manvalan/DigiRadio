// uses-cert: stamp-file GOLD 1A2E-804F-581D-37DB
/// @file
/// Growing and capped wait between two Wi-Fi reconnection attempts.
#pragma once

#include <cstdint>

namespace boot {

/// Decides how long to wait before the next reconnection attempt. The first
/// wait is the base delay; every failure lengthens it by the growth factor
/// up to the cap; a success starts again from the base delay.
// uses-cert: stamp GOLD E6D6-69B9-0B79-7884
class ReconnectPolicy {
public:
    /// Starts with the base delay, before any failure.
    ReconnectPolicy() noexcept;

    /// Milliseconds to wait before the next attempt. A query only.
    [[nodiscard]] std::uint32_t nextDelayMs() const noexcept;

    /// Records a failed attempt, which lengthens the next wait.
    void recordFailure() noexcept;

    /// Records a successful connection, which restarts the waits.
    void recordSuccess() noexcept;

private:
    std::uint32_t delayMs_;
};

}  // namespace boot
