// uses-cert: stamp-file GOLD 9298-47B7-FB16-DA82
/// @file
/// The restart task: it waits and reboots while the caller goes on.

#include "boot_shell/deferred_restart.hpp"

#include <cstdint>

#include "boot_shell/task_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 5681-DF3B-B53C-09FE
DeferredRestart::DeferredRestart(IEspTaskApi& tasks,
                                 IEspRestartApi& chip) noexcept
    : tasks_(tasks), chip_(chip)
{
}

/// The flag is taken before the task starts, so that two callers at the same
/// time cannot both start one.
// uses-cert: stamp GOLD 41C3-6FAE-079D-577F
void DeferredRestart::restartAfter(core::Delay<core::ms> delay)
{
    RestartState idle = RestartState::Idle;
    if (!state_.compare_exchange_strong(idle, RestartState::Scheduled)) {
        return;
    }
    delay_ = delay;
    if (!tasks_.createTask(spec())) {
        state_ = RestartState::Immediate;
        chip_.restartAfter(core::Delay<core::ms>{0});
    }
}

// uses-cert: stamp GOLD 4F02-5C84-8550-1276
RestartState DeferredRestart::state() const noexcept
{
    return state_;
}

/// The restart does not return on the target; if it did, the task parks
/// itself, because a FreeRTOS task must not return.
// uses-cert: stamp GOLD B7C5-1A3E-2CB7-4861
void DeferredRestart::entry(void* context)
{
    auto* restart = static_cast<DeferredRestart*>(context);
    restart->chip_.restartAfter(restart->delay_);
    restart->tasks_.suspendCurrent();
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD 79EF-3614-3A43-6CDF
TaskSpec DeferredRestart::spec() noexcept
{
    return TaskSpec{&DeferredRestart::entry, this, kRestartTaskName,
                    kRestartTaskStackBytes, kRestartTaskPriority};
}

}  // namespace boot_shell
