// uses-cert: stamp-file GOLD E2E0-06DA-EE3D-9168
/// @file
/// The restart task: it waits and reboots while the caller goes on.

#include "boot_shell/deferred_restart.hpp"

#include <cstdint>

#include "boot_shell/task_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD E122-FF12-248A-DBB4
DeferredRestart::DeferredRestart(IEspTaskApi& tasks,
                                 IEspRestartApi& chip) noexcept
    : tasks_(tasks), chip_(chip)
{
}

/// The flag is taken before the task starts, so that two callers at the same
/// time cannot both start one.
// uses-cert: stamp GOLD 7FDD-1B61-A6F8-711B
void DeferredRestart::restartAfter(std::uint32_t delayMs)
{
    RestartState idle = RestartState::Idle;
    if (!state_.compare_exchange_strong(idle, RestartState::Scheduled)) {
        return;
    }
    delayMs_ = delayMs;
    if (!tasks_.createTask(spec())) {
        state_ = RestartState::Immediate;
        chip_.restartAfter(0);
    }
}

// uses-cert: stamp GOLD CEF3-8861-8E9F-0067
RestartState DeferredRestart::state() const noexcept
{
    return state_;
}

/// The restart does not return on the target; if it did, the task parks
/// itself, because a FreeRTOS task must not return.
// uses-cert: stamp GOLD 7688-4DC9-55A7-70A9
void DeferredRestart::entry(void* context)
{
    auto* restart = static_cast<DeferredRestart*>(context);
    restart->chip_.restartAfter(restart->delayMs_);
    restart->tasks_.suspendCurrent();
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD D7A6-AC63-CEAA-C8F0
TaskSpec DeferredRestart::spec() noexcept
{
    return TaskSpec{&DeferredRestart::entry, this, kRestartTaskName,
                    kRestartTaskStackBytes, kRestartTaskPriority};
}

}  // namespace boot_shell
