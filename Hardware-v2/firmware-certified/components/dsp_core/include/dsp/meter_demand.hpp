// uses-cert: stamp-file GOLD 3682-CEF7-8CEB-A557
/// @file
/// Whether someone is looking at the meters.
#pragma once

#include <atomic>

#include "dsp/boot_instant.hpp"
#include "dsp/meter_sweep_constants.hpp"

namespace dsp {

/// The last request for the meters. Any task notes it; the DSP task asks.
// uses-cert: stamp GOLD 6CB3-749C-F2D0-C2F4
class MeterDemand {
public:
    /// Someone asks for the meters now.
    // uses-cert: stamp GOLD E502-DE0C-98A7-A548
    void note(BootInstant now) noexcept
    {
        until_ = now.after(kMeterDemandWindow);
    }

    /// Whether someone asked within kMeterDemandWindow; never before the
    /// first request.
    // uses-cert: stamp GOLD 45F6-0B34-494C-55CA
    [[nodiscard]] bool fresh(BootInstant now) const noexcept
    {
        return now < until_.load();
    }

private:
    std::atomic<BootInstant> until_{};
};

}  // namespace dsp
