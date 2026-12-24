// uses-cert: stamp-file GOLD 3F1E-64CB-5480-4AD8
/// @file
/// Check of the battery faults that the charger reports.
#pragma once

#include <cstdint>

#include "diag/reading_cell.hpp"
#include "power/power_observers.hpp"

namespace diag {

/// Verdict of BAT_FAULT and NTC_FAULT of the BQ25896, from the readings of
/// the power monitor. Only the faults present now count, not the latched
/// ones. It is expected only with a battery declared.
// uses-cert: stamp GOLD 31C7-AE9F-9330-F0BD
class BatteryCheck final : public IDiagCheck,
                           public power::IChargerObserver {
public:
    /// Records one real reading of the charger.
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& status,
        std::uint32_t nowMs) override;

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    ReadingCell cell_;
};

}  // namespace diag
