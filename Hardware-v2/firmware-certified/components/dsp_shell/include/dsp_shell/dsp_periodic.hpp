// uses-cert: stamp-file GOLD 5B31-DA08-4798-9A5F
/// @file
/// The DSP tick as the work of a periodic task.
#pragma once

#include "core/periodic.hpp"
#include "dsp/dsp_task_tick.hpp"

namespace dsp_shell {

/// Runs one tick of the DSP task at each period.
// uses-cert: stamp GOLD CB16-CD55-834D-0487
class DspPeriodic final : public core::IPeriodic {
public:
    /// The tick must outlive the object.
    // uses-cert: stamp GOLD 253C-8DEB-20D9-D473
    explicit DspPeriodic(dsp::DspTaskTick& work) noexcept : work_(work) {}

    /// One tick. The instant is not used: the tick reads its own clock,
    /// again after a bring-up that lasts longer than a period.
    void tick(core::Instant<core::ms> now) override;

private:
    dsp::DspTaskTick& work_;
};

}  // namespace dsp_shell
