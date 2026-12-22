// uses-cert: stamp-file GOLD 024C-FA3C-AE4D-3581
/// @file
/// Ways to run several periodic works from one task.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "boot/periodic_constants.hpp"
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

/// Why a list of works is refused.
enum class PeriodicListError : std::uint8_t {
    TooMany,
    MissingJob
};

/// Immutable, bounded list of works ticked one after the other, in the order
/// given. It does not own them: they must outlive it and every copy of it.
// uses-cert: stamp GOLD 40D3-6C0D-A359-7D5F
class PeriodicList final : public core::IPeriodic {
public:
    /// The list of the given works, or why they are refused. A list without
    /// works is valid. Pure.
    [[nodiscard]] static std::expected<PeriodicList, PeriodicListError>
    make(std::span<core::IPeriodic* const> jobs);

    /// Ticks every work with the same instant.
    void tick(core::Instant<core::ms> now) override;

private:
    PeriodicList() = default;

    std::array<core::IPeriodic*, kMaxPeriodicJobs> jobs_{};
    std::size_t count_ = 0;
};

}  // namespace boot
