// uses-cert: stamp-file GOLD 262F-2084-7BDD-C0FE
/// @file
/// The plan of the DSP task for the periodic task of the system.
#pragma once

#include "boot_shell/periodic_task.hpp"

namespace dsp_shell {

/// Identity, stack, priority and period of the DSP task. The core is not part
/// of the plan: PinnedTaskApi holds it.
[[nodiscard]] boot_shell::PeriodicPlan dspTaskPlan() noexcept;

}  // namespace dsp_shell
