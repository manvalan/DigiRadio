// uses-cert: stamp-file GOLD 5EF0-709D-5E41-72F7
/// @file
/// Ways to run several periodic works from one task.
#pragma once

#include <optional>

#include "core/periodic.hpp"

namespace boot {

/// Runs two works one after the other on every tick, the first one first.
// uses-cert: stamp GOLD 7773-99E8-11AC-A4A3
class PeriodicPair final : public core::IPeriodic {
public:
    /// Uses the two works, which the caller keeps alive.
    PeriodicPair(core::IPeriodic& first, core::IPeriodic& second) noexcept;

    /// Ticks the first work, then the second.
    void tick(core::Instant<core::ms> now) override;

private:
    core::IPeriodic& first_;
    core::IPeriodic& second_;
};

/// Passes a tick to its work at most once in every period. The first tick
/// always goes through.
// uses-cert: stamp GOLD C04F-168B-79E6-81A4
class ThrottledPeriodic final : public core::IPeriodic {
public:
    /// Uses the work, which the caller keeps alive, at the given period.
    ThrottledPeriodic(core::IPeriodic& work,
                      core::Delay<core::ms> period) noexcept;

    /// Ticks the work when the period has passed since its last tick.
    void tick(core::Instant<core::ms> now) override;

private:
    core::IPeriodic& work_;
    core::Delay<core::ms> period_;
    /// Instant of the last tick passed on; empty until the first one.
    std::optional<core::Instant<core::ms>> last_{};
};

}  // namespace boot
