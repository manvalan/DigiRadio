// uses-cert: stamp-file GOLD 9ADB-049B-E543-5753
/// @file
/// Debounce and hysteresis of the low battery.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "power/battery_state.hpp"
#include "power/power_status.hpp"
#include "power/power_thresholds_constants.hpp"

namespace power {

/// One reading of the cell.
// uses-cert: stamp GOLD 23B3-BE45-3667-36C0
struct BatterySample {
    /// State of charge, in whole percent.
    core::Ratio<core::percent> charge;
    /// Cell voltage.
    core::Voltage<core::mV> cell;
};

/// Follows the samples of a cell that runs the board alone. A level counts
/// after its threshold was crossed for kBatteryHold without a break; only a
/// sample beyond both clearing margins brings it back to Normal.
// uses-cert: stamp GOLD 18E7-09F9-3323-4C12
class LowBatteryTracker {
public:
    /// Takes one sample.
    void observe(
        const BatterySample& sample, core::Instant<core::ms> now) noexcept;

    /// The level the samples so far have left.
    [[nodiscard]] BatteryState level() const noexcept;

    /// A round without a reading: the debounces start again, and the level
    /// already confirmed is kept for the next reading.
    void interrupt() noexcept;

    /// Forgets the debounces and the level: the input is present.
    void reset() noexcept;

private:
    /// Since when a threshold has been crossed; empty while it is not.
    using Since = std::optional<core::Instant<core::ms>>;

    /// The level this sample leads to, once the debounces are up to date.
    [[nodiscard]] BatteryState levelAfter(
        const BatterySample& sample,
        core::Instant<core::ms> now) const noexcept;

    Since warnSince_{};
    Since cutSince_{};
    BatteryState level_{BatteryState::Normal};
};

/// Applies the tracker to a power status: only a cell read while VBUS_GD
/// says there is no input counts.
// uses-cert: stamp GOLD FFD8-C2F4-B7F2-DC58
class BatteryWatch {
public:
    /// The state of this round. Normal whenever the input is present, with
    /// or without the gauge; Unknown without VBUS_GD, or without the level
    /// of the gauge on battery.
    [[nodiscard]] BatteryState observe(
        const PowerStatus& status, core::Instant<core::ms> now) noexcept;

private:
    LowBatteryTracker tracker_;
};

}  // namespace power
