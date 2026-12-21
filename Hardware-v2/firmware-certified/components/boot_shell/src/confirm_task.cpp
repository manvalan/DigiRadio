// uses-cert: stamp-file GOLD 122E-1BC6-9174-FF0A
/// @file
/// The confirm loop: one period at a time, with the stop condition asked
/// before each one.

#include "boot_shell/confirm_task.hpp"

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot_shell/task_constants.hpp"

namespace boot_shell {

/// Keeps the seam that starts the task and the collaborators of the loop.
// uses-cert: stamp GOLD 4E5A-F4EF-6454-5801
ConfirmTask::ConfirmTask(IEspTaskApi& tasks, ConfirmTaskParts parts) noexcept
    : tasks_(tasks), parts_(parts)
{
}

/// Registers the heartbeat first, so the task is never seen as missing, then
/// creates the task. A failure of either step is reported as a start failure.
// uses-cert: stamp GOLD A73D-DFB1-AEC9-79F5
std::expected<void, boot::BootError> ConfirmTask::start()
{
    const auto registered =
        parts_.monitor.registerTask(kConfirmTaskId, parts_.clock.nowMs());
    if (!registered) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    const auto created = tasks_.createTask(spec());
    if (!created) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

/// Asks the stop condition before each period, then waits the poll period.
/// A period that fails is retried at the next one: the cycle keeps its state.
// uses-cert: stamp GOLD 8B86-D676-01DE-8835
void ConfirmTask::runPeriods()
{
    while (parts_.run.keepRunning()) {
        tick();
        parts_.delay.waitMs(boot::kConfirmPollMs);
    }
}

/// The system calls the entry with the task as its context. When the loop
/// ends the task suspends itself: a task that returned would be deleted.
// uses-cert: stamp GOLD E91A-671A-3A15-8BEF
void ConfirmTask::entry(void* context)
{
    auto* task = static_cast<ConfirmTask*>(context);
    task->runPeriods();
    task->tasks_.suspendCurrent();
}

/// One period: the heartbeat is beaten first, so that a slow check cannot
/// look like a stuck task; then the live checks; then the decision.
// uses-cert: stamp GOLD 0700-1F24-35C6-7C9F
void ConfirmTask::tick()
{
    const std::uint32_t nowMs = parts_.clock.nowMs();
    static_cast<void>(parts_.monitor.beat(kConfirmTaskId, nowMs));
    parts_.checks.runLiveChecks();
    static_cast<void>(parts_.app.confirmTick(nowMs));
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD 67CD-67CC-A177-D885
TaskSpec ConfirmTask::spec() noexcept
{
    return TaskSpec{&ConfirmTask::entry, this, kConfirmTaskName,
                    kConfirmTaskStackWords, kConfirmTaskPriority};
}

}  // namespace boot_shell
