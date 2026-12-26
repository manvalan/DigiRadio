// uses-cert: stamp-file GOLD 5B0E-7010-D109-19CE
/// @file
/// How far the trial of the running image has gone, read from what the
/// confirm task publishes, so that any task may ask.
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/self_test_report.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"

namespace boot {

/// What the trial still waits for, the first missing in this order: None
/// once confirmed; Listening, analog-on time (the radio never powers the
/// analog side on to confirm itself); Checks, a check not passed; Boot, the
/// uptime that proves the boot holds; Site, the consent.
enum class TrialWaiting : std::uint8_t { None, Listening, Checks, Boot, Site };

/// The trial at one instant. A confirmed image reads as a matured window
/// with nothing pending.
// uses-cert: stamp GOLD 253D-255A-48AF-DEDD
struct TrialSnapshot {
    /// Continuous analog-on time of this boot, at most the window.
    core::Delay<core::s> audio;
    /// Analog-on time the confirmation needs now.
    core::Delay<core::s> required;
    /// Checks not passed, NotRun ones included.
    std::vector<CheckId> pending;
    /// What is missing first.
    TrialWaiting waiting;
};

/// Name of what the trial waits for, in JSON.
[[nodiscard]] std::string_view trialWaitingName(
    TrialWaiting waiting) noexcept;

/// Uptime after which the boot counts as stable, for the analog-on time
/// the consent in force needs: five minutes under a Release consent, ten
/// otherwise. The guard and the trial read the same one.
[[nodiscard]] core::Delay<core::s> stableUptimeFor(
    core::Delay<core::s> required) noexcept;

/// The trial at the instant. It changes nothing.
[[nodiscard]] TrialSnapshot trialSnapshot(const AnalogOnWindow& window,
                                          const ConfirmProgress& progress,
                                          core::Instant<core::ms> now);

}  // namespace boot
