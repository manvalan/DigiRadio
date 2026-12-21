// uses-cert: stamp-file GOLD A838-6002-9E6E-1E39
/// @file
/// The periodic loop: the stop condition is asked before each period.

#include "boot_shell/periodic_task.hpp"

#include <cstdint>

namespace boot_shell {

/// Keeps the seam that starts the task, the collaborators and the plan.
// uses-cert: stamp GOLD BF51-D863-C332-088B
PeriodicTask::PeriodicTask(IEspTaskApi& tasks, PeriodicParts parts,
                           PeriodicPlan plan) noexcept
    : tasks_(tasks), parts_(parts), plan_(plan)
{
}

/// Registers the heartbeat first, so the task is never seen as missing, then
/// creates the task. A failure of either step is reported as a start failure.
// uses-cert: stamp GOLD 7489-B2BF-F20D-558A
std::expected<void, boot::BootError> PeriodicTask::start()
{
    const auto registered =
        parts_.monitor.registerTask(plan_.id, parts_.clock.nowMs());
    if (!registered) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    const auto created = tasks_.createTask(spec());
    if (!created) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

/// Asks the stop condition before each period, then waits the period.
// uses-cert: stamp GOLD DC6C-7875-94EA-C032
void PeriodicTask::runPeriods()
{
    while (parts_.run.keepRunning()) {
        tick();
        parts_.delay.waitMs(plan_.periodMs);
    }
}

/// The system calls the entry with the task as its context. When the loop
/// ends the task suspends itself: a task that returned would be deleted.
// uses-cert: stamp GOLD A67D-D267-C8AF-014C
void PeriodicTask::entry(void* context)
{
    auto* task = static_cast<PeriodicTask*>(context);
    task->runPeriods();
    task->tasks_.suspendCurrent();
}

/// The heartbeat is beaten first, so that a slow piece of work cannot look
/// like a stuck task; then the work is ticked with the same uptime.
// uses-cert: stamp GOLD 585B-247C-395F-E056
void PeriodicTask::tick()
{
    const std::uint32_t nowMs = parts_.clock.nowMs();
    static_cast<void>(parts_.monitor.beat(plan_.id, nowMs));
    parts_.work.tick(nowMs);
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD 7B8B-50DA-743B-BA19
TaskSpec PeriodicTask::spec() noexcept
{
    return TaskSpec{&PeriodicTask::entry, this, plan_.name, plan_.stackWords,
                    plan_.priority};
}

}  // namespace boot_shell
