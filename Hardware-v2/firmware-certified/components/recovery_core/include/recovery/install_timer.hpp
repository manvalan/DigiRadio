// uses-cert: stamp-file GOLD D452-D1D3-26C9-CC18
/// @file
/// The two times of the installer: the wait before another try and the time
/// the try under way has.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "core/quantity.hpp"

namespace recovery {

/// Times measured on the monotonic clock, forgotten at a restart.
// uses-cert: stamp GOLD 8C98-B391-E736-719F
class InstallTimer {
public:
    /// The clock outlives the timer.
    // uses-cert: stamp GOLD 84DD-5AA8-672A-CC1E
    explicit InstallTimer(const core::IMonotonicClock& clock) noexcept
        : clock_(&clock)
    {
    }

    /// Starts the time of an installation, or of a restore.
    void start() noexcept;

    /// No try for as long as that.
    void retryAfter(core::Delay<core::ms> wait) noexcept;

    /// True while the wait lasts.
    [[nodiscard]] bool waiting() const noexcept;

    /// True once the time started last is over.
    [[nodiscard]] bool expired() const noexcept;

private:
    const core::IMonotonicClock* clock_;
    std::optional<core::Instant<core::ms>> retryAt_;
    std::optional<core::Instant<core::ms>> deadline_;
};

}  // namespace recovery
