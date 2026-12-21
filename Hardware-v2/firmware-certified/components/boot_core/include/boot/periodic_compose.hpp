// uses-cert: stamp-file GOLD DCE3-8BBB-8895-5605
/// @file
/// Ways to run several periodic works from one task.
#pragma once

#include <cstdint>

#include "boot/periodic.hpp"

namespace boot {

/// Runs two works one after the other on every tick, the first one first.
// uses-cert: stamp GOLD 6FD2-DA5D-59EB-F4EF
class PeriodicPair final : public IPeriodic {
public:
    /// Uses the two works, which the caller keeps alive.
    PeriodicPair(IPeriodic& first, IPeriodic& second) noexcept;

    /// Ticks the first work, then the second.
    void tick(std::uint32_t nowMs) override;

private:
    IPeriodic& first_;
    IPeriodic& second_;
};

/// Passes a tick to its work at most once in every period. The first tick
/// always goes through; the difference of times tolerates a counter wrap.
// uses-cert: stamp GOLD AFC7-59EA-0154-898B
class ThrottledPeriodic final : public IPeriodic {
public:
    /// Uses the work, which the caller keeps alive, at the given period.
    ThrottledPeriodic(IPeriodic& work, std::uint32_t periodMs) noexcept;

    /// Ticks the work when the period has passed since its last tick.
    void tick(std::uint32_t nowMs) override;

private:
    IPeriodic& work_;
    std::uint32_t periodMs_;
    std::uint32_t lastMs_{0};
    bool hasTicked_{false};
};

}  // namespace boot
