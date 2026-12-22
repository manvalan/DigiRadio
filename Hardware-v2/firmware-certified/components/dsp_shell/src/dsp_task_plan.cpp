// uses-cert: stamp-file GOLD 555C-F6F1-B187-3AC7
/// @file
/// The values of the DSP task in the form of the periodic task.

#include "dsp_shell/dsp_task_plan.hpp"

#include <cstdint>

#include "dsp_shell/dsp_task_constants.hpp"

namespace dsp_shell {

static_assert(kDspTaskPeriod < boot::kHeartbeatTimeout,
              "the DSP task must beat well inside the heartbeat timeout");

// uses-cert: stamp GOLD 9AE6-2323-7C21-0289
boot_shell::PeriodicPlan dspTaskPlan() noexcept
{
    // The seam of the system counts the stack in bytes, whatever its name.
    return boot_shell::PeriodicPlan{
        kDspTaskId, kDspTaskName,
        static_cast<std::uint32_t>(kDspTaskStack.value()),
        kDspTaskPriority.value().value(), kDspTaskPeriod};
}

}  // namespace dsp_shell
