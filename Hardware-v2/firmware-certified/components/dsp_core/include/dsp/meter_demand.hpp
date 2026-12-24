// uses-cert: stamp-file GOLD 529A-A3ED-4A17-FA9C
/// @file
/// Whether someone is looking at the meters.
#pragma once

#include <atomic>

#include "dsp/boot_instant.hpp"
#include "dsp/meter_sweep_constants.hpp"

namespace dsp {

/// The last request for the meters. Any task notes it; the DSP task asks.
// uses-cert: stamp GOLD 3E7F-4B56-3757-9408
class MeterDemand {
public:
    /// Someone asks for the meters now.
    // uses-cert: stamp GOLD 0C21-AA50-E970-180C
    void note(BootInstant now) noexcept
    {
        until_ = now.after(kMeterDemandWindow);
    }

    /// Whether someone asked within kMeterDemandWindow; never before the
    /// first request.
    // uses-cert: stamp GOLD C250-46CC-A0E9-1C8D
    [[nodiscard]] bool fresh(BootInstant now) const noexcept
    {
        return now < until_.load();
    }

private:
    std::atomic<BootInstant> until_{};
};

}  // namespace dsp
