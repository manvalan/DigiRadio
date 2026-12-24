// uses-cert: stamp-file GOLD EBEA-C543-48CF-A9C1
/// @file
/// The periodic loop: the stop condition is asked before each period.

#include "boot_shell/periodic_task.hpp"

#include <cstdint>

namespace boot_shell {

/// Keeps the seam that starts the task, the collaborators and the plan.
// uses-cert: stamp GOLD C116-D759-215F-FE8F
PeriodicTask::PeriodicTask(IEspTaskApi& tasks, PeriodicParts parts,
                           PeriodicPlan plan) noexcept
    : tasks_(tasks), parts_(parts), plan_(plan)
{
}

/// Registers the heartbeat first, so the task is never seen as missing, then
/// creates the task. A failure of either step is reported as a start failure.
// uses-cert: stamp GOLD 8B43-99CB-339F-1E61
std::expected<void, boot::BootError> PeriodicTask::start()
{
    const auto registered =
        parts_.monitor.registerTask(plan_.id, parts_.clock.now());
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
// uses-cert: stamp GOLD 8671-2E95-98E0-534C
void PeriodicTask::runPeriods()
{
    while (parts_.run.keepRunning()) {
        tick();
        parts_.delay.wait(plan_.period);
    }
}

/// The system calls the entry with the task as its context. When the loop
/// ends the task suspends itself: a task that returned would be deleted.
// uses-cert: stamp GOLD CA16-2BB7-1D10-77C6
void PeriodicTask::entry(void* context)
{
    auto* task = static_cast<PeriodicTask*>(context);
    task->runPeriods();
    task->tasks_.suspendCurrent();
}

/// The heartbeat is beaten first, so that a slow piece of work cannot look
/// like a stuck task; then the work is ticked with the same instant.
// uses-cert: stamp GOLD 5495-EA9D-B93A-DECF
void PeriodicTask::tick()
{
    const core::Instant<core::ms> now = parts_.clock.now();
    static_cast<void>(parts_.monitor.beat(plan_.id, now));
    parts_.work.tick(now);
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD FB74-3730-20A8-3017
TaskSpec PeriodicTask::spec() noexcept
{
    return TaskSpec{&PeriodicTask::entry, this, plan_.name, plan_.stackWords,
                    plan_.priority};
}

}  // namespace boot_shell
