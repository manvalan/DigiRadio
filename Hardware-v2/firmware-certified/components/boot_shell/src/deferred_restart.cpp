// uses-cert: stamp-file GOLD 7B23-564A-6936-6828
/// @file
/// The restart task: it waits and reboots while the caller goes on.

#include "boot_shell/deferred_restart.hpp"

#include <cstdint>

#include "boot_shell/task_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 4582-FD9C-9992-D5F4
DeferredRestart::DeferredRestart(IEspTaskApi& tasks,
                                 IEspRestartApi& chip) noexcept
    : tasks_(tasks), chip_(chip)
{
}

/// The flag is taken before the task starts, so that two callers at the same
/// time cannot both start one.
// uses-cert: stamp GOLD CEF2-243B-2043-3F27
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

// uses-cert: stamp GOLD 84A6-F7EE-F4F4-78FB
RestartState DeferredRestart::state() const noexcept
{
    return state_;
}

/// The restart does not return on the target; if it did, the task parks
/// itself, because a FreeRTOS task must not return.
// uses-cert: stamp GOLD 5337-35CB-1B39-D466
void DeferredRestart::entry(void* context)
{
    auto* restart = static_cast<DeferredRestart*>(context);
    restart->chip_.restartAfter(restart->delay_);
    restart->tasks_.suspendCurrent();
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD 4C01-CA59-9B10-CAF2
TaskSpec DeferredRestart::spec() noexcept
{
    return TaskSpec{&DeferredRestart::entry, this, kRestartTaskName,
                    kRestartTaskStackBytes, kRestartTaskPriority};
}

}  // namespace boot_shell
