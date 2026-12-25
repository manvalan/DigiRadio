// uses-cert: stamp-file GOLD 2F0E-45CC-0C2F-16E3
/// @file
/// Estimates of what the battery gives, from the gauge and the history. The
/// board measures no current: with VBUS there is nothing to estimate from.
#pragma once

#include <optional>

#include "core/quantity.hpp"
#include "power/electrical_history.hpp"
#include "power/power_status.hpp"

namespace power {

/// The average over the latest continuous run on battery.
// uses-cert: stamp GOLD 9E14-564D-F8AD-B8A4
struct WindowEstimate {
    /// Current out of the cell.
    core::Current<core::mA> current;
    /// What one step of SOC is worth over the run, rounded up.
    core::Current<core::mA> quantization;
    /// Power, at the mean cell voltage of the run.
    core::Power<core::mW> power;
    /// Time from the first to the last sample of the run.
    core::Delay<core::s> span;
};

/// Every estimate there is; a figure that cannot be told is absent.
// uses-cert: stamp GOLD CE7E-E2B2-2789-1F03
struct DrainFigures {
    /// From CRATE, now.
    std::optional<core::Current<core::mA>> rate{};
    /// From the fall of SOC over the run.
    std::optional<WindowEstimate> window{};
    /// Energy since VBUS was seen to leave.
    std::optional<core::Energy<core::mWh>> sinceUnplug{};
};

/// Whether VBUS was read and is not there.
[[nodiscard]] bool onBattery(const PowerStatus& status) noexcept;

/// CRATE times the capacity; nothing with VBUS, without CRATE, or when the
/// gauge does not say the charge falls.
[[nodiscard]] std::optional<core::Current<core::mA>> rateCurrent(
    const PowerStatus& status,
    core::Charge<core::mAh> capacity) noexcept;

/// Fall of SOC over the run, times the capacity, over its time. Nothing
/// under kWindowMinimum or under kWindowMinimumSteps.
[[nodiscard]] std::optional<WindowEstimate> windowEstimate(
    const ElectricalHistory& history,
    core::Charge<core::mAh> capacity) noexcept;

/// Fall of SOC since the first sample without VBUS, times the energy of the
/// cell. Nothing unless the sample before the run, one minute earlier, had
/// VBUS: otherwise the unplug was not seen.
[[nodiscard]] std::optional<core::Energy<core::mWh>> energySinceUnplug(
    const ElectricalHistory& history,
    core::Energy<core::mWh> energy) noexcept;

/// The three estimates with the nameplate figures of the cell; all absent
/// unless the status is on battery.
[[nodiscard]] DrainFigures drainOf(
    const PowerStatus& status, const ElectricalHistory& history) noexcept;

}  // namespace power
