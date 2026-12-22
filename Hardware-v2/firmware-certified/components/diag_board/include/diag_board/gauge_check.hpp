// uses-cert: stamp-file GOLD 044D-2B6C-1798-D74A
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
// uses-cert: stamp GOLD D9E9-DA85-E692-C5B5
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
