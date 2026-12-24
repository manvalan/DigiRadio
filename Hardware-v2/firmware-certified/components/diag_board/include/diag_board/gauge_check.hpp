// uses-cert: stamp-file GOLD FC6D-9507-2FEC-2575
/// @file
/// Check of the MAX17048 fuel gauge.
#pragma once

#include <cstdint>

#include "diag/reading_cell.hpp"
#include "power/power_observers.hpp"

namespace diag {

/// Verdict of the gauge from the readings of the power monitor. A reading
/// of the first second is "warming", as the charge it gives is not valid
/// yet. It passes only for a MAX17048 with a plausible cell voltage and
/// charge register. It is expected only with a battery declared.
// uses-cert: stamp GOLD 05F7-91A8-7BDD-E4B2
class GaugeCheck final : public IDiagCheck, public power::IGaugeObserver {
public:
    /// Records one real reading of the gauge.
    void onReading(
        const platform::PlatformResult<power::GaugeReading>& reading,
        std::uint32_t nowMs) override;

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    ReadingCell cell_;
};

}  // namespace diag
