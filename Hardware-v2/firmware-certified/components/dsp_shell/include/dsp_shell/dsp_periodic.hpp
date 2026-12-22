// uses-cert: stamp-file GOLD 2A0F-A943-3C2A-54EB
/// @file
/// The DSP tick as the work of a periodic task.
#pragma once

#include "core/periodic.hpp"
#include "dsp/dsp_task_tick.hpp"

namespace dsp_shell {

/// Runs one tick of the DSP task at each period.
// uses-cert: stamp GOLD AB5A-1AF6-1B46-BAA9
class DspPeriodic final : public core::IPeriodic {
public:
    /// The tick must outlive the object.
    // uses-cert: stamp GOLD 94C3-200F-EFC6-DA9C
    explicit DspPeriodic(dsp::DspTaskTick& work) noexcept : work_(work) {}

    /// One tick. The instant is not used: the tick reads its own clock,
    /// again after a bring-up that lasts longer than a period.
    void tick(core::Instant<core::ms> now) override;

private:
    dsp::DspTaskTick& work_;
};

}  // namespace dsp_shell
