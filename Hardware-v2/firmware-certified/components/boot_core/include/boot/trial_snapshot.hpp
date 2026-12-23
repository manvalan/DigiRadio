// uses-cert: stamp-file GOLD A43D-B3AF-0A5E-C6F6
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
// uses-cert: stamp GOLD 15A6-B0FB-1E75-D2D7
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
