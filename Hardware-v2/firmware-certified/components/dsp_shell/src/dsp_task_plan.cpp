// uses-cert: stamp-file GOLD B352-596A-5B4F-17A6
/// @file
/// The values of the DSP task in the form of the periodic task.

#include "dsp_shell/dsp_task_plan.hpp"

#include <cstdint>

#include "dsp_shell/dsp_task_constants.hpp"

namespace dsp_shell {

static_assert(kDspTaskPeriod < boot::kHeartbeatTimeout,
              "the DSP task must beat well inside the heartbeat timeout");

// uses-cert: stamp GOLD E985-C713-73A0-C9E4
boot_shell::PeriodicPlan dspTaskPlan() noexcept
{
    // The seam of the system counts the stack in bytes, whatever its name.
    return boot_shell::PeriodicPlan{
        kDspTaskId, kDspTaskName,
        static_cast<std::uint32_t>(kDspTaskStack.value()),
        kDspTaskPriority.value().value(), kDspTaskPeriod};
}

}  // namespace dsp_shell
