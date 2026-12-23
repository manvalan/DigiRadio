// uses-cert: stamp-file GOLD E800-C490-4210-CB83
/// @file
/// The A2DP state as an order follows it: what the module told and when to
/// ask again.
#pragma once

#include <optional>

#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_job_run.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// Follows the state from the last restart() and times the step of the order
/// that uses it.
// uses-cert: stamp GOLD 48AF-54D5-604C-3133
class BtA2dpProbe {
public:
    /// Forgets the state told before: only what comes next counts.
    void restart(core::Instant<core::ms> now) noexcept;

    /// A step of the order starts: the time of hasPassed() runs from now.
    void enterStep(core::Instant<core::ms> now) noexcept;

    /// Takes a line of the module.
    void onEvent(const BtEvent& event) noexcept;

    /// Records that the question of askLine() was written.
    void markAsked(core::Instant<core::ms> now) noexcept;

    /// The question of the state, when kBtProbePeriodMs have passed.
    [[nodiscard]] std::optional<BtJobLine> askLine(
        core::Instant<core::ms> now) const noexcept;

    /// Whether the step has lasted that long.
    [[nodiscard]] bool hasPassed(core::Instant<core::ms> now,
                                 core::Delay<core::ms> wait) const noexcept;

    /// The last state told.
    [[nodiscard]] A2dpState state() const noexcept;

    /// The module is free for a new connection: it said standby, or
    /// kBtIdleWaitMs have passed.
    [[nodiscard]] bool isFree(core::Instant<core::ms> now) const noexcept;

    /// The audio is where it ends up (state 5), or kBtStreamWaitMs passed.
    [[nodiscard]] bool isSettled(core::Instant<core::ms> now) const noexcept;

    /// Connected or streaming.
    [[nodiscard]] bool isLinked() const noexcept;

    /// The module said it was connecting and is back in standby.
    [[nodiscard]] bool hasGivenUp() const noexcept;

private:
    A2dpTracker tracker_;
    core::Instant<core::ms> since_{core::Delay<core::ms>{0}};
    std::optional<core::Instant<core::ms>> asked_;
    bool tried_ = false;
    bool settled_ = false;
};

}  // namespace bt1058
