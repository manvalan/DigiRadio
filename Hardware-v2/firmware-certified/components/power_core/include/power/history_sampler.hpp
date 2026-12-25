// uses-cert: stamp-file GOLD 4185-CCB8-B1F0-6A16
/// @file
/// Takes one sample a minute from the rounds of the power monitor.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "power/history_cell.hpp"
#include "power/loads_view.hpp"
#include "power/power_observers.hpp"

namespace power {

/// Told each round, it keeps the first one of every minute. It touches no
/// bus. Everything outlives it.
// uses-cert: stamp GOLD 539E-4400-A479-3E8A
class HistorySampler final : public IPowerStatusObserver {
public:
    /// Samples into the cell, by the clock, with the loads of the view.
    // uses-cert: stamp GOLD 7304-9AF1-F57B-CBE7
    HistorySampler(HistoryCell& cell, const core::IMonotonicClock& clock,
                   const ILoadsView& loads) noexcept
        : cell_{cell}, clock_{clock}, loads_{loads}
    {
    }

    /// Keeps the round when its minute has no sample yet; otherwise only
    /// marks VBUS, when it is there.
    void onRound(
        const PowerStatus& status, const ChargeDecision& charge) override;

private:
    HistoryCell& cell_;
    const core::IMonotonicClock& clock_;
    const ILoadsView& loads_;
    std::optional<UptimeMinute> last_;
};

}  // namespace power
