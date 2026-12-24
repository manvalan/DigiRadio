// uses-cert: stamp-file GOLD 3ECA-009C-5246-DA94
/// @file
/// How far the trial of the running image has gone, read from what the
/// confirm task publishes, so that any task may ask.
#pragma once

#include <vector>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/self_test_report.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"

namespace boot {

/// The trial at one instant. A confirmed image reads as a matured window
/// with nothing pending.
// uses-cert: stamp GOLD 6F3B-7743-803F-B0D8
struct TrialSnapshot {
    /// Continuous analog-on time of this boot, at most the confirm window.
    core::Delay<core::s> audio;
    /// Checks not passed, NotRun ones included.
    std::vector<CheckId> pending;
};

/// The trial at the instant. It changes nothing.
[[nodiscard]] TrialSnapshot trialSnapshot(const AnalogOnWindow& window,
                                          const ConfirmProgress& progress,
                                          core::Instant<core::ms> now);

}  // namespace boot
