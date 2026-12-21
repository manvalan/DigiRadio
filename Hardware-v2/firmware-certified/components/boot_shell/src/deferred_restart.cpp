// uses-cert: stamp-file GOLD DED5-D3A1-C31C-4C58
/// @file
/// The restart task: it waits and reboots while the caller goes on.

#include "boot_shell/deferred_restart.hpp"

#include <cstdint>

#include "boot_shell/task_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 67BD-8C0F-8452-E0C8
DeferredRestart::DeferredRestart(IEspTaskApi& tasks,
                                 IEspRestartApi& chip) noexcept
    : tasks_(tasks), chip_(chip)
{
}

/// The flag is taken before the task starts, so that two callers at the same
/// time cannot both start one.
// uses-cert: stamp GOLD ADB5-9B38-FCAA-3186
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

// uses-cert: stamp GOLD 85AC-CCA3-B6FA-53DC
RestartState DeferredRestart::state() const noexcept
{
    return state_;
}

/// The restart does not return on the target; if it did, the task parks
/// itself, because a FreeRTOS task must not return.
// uses-cert: stamp GOLD EC5D-FC38-A549-27C8
void DeferredRestart::entry(void* context)
{
    auto* restart = static_cast<DeferredRestart*>(context);
    restart->chip_.restartAfter(restart->delayMs_);
    restart->tasks_.suspendCurrent();
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD 9567-70BE-9F7A-E705
TaskSpec DeferredRestart::spec() noexcept
{
    return TaskSpec{&DeferredRestart::entry, this, kRestartTaskName,
                    kRestartTaskStackWords, kRestartTaskPriority};
}

}  // namespace boot_shell
