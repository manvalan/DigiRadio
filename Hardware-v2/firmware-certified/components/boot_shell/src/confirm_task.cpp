// uses-cert: stamp-file GOLD C5A2-F007-0635-8D59
/// @file
/// The confirm loop: one period at a time, with the stop condition asked
/// before each one.

#include "boot_shell/confirm_task.hpp"

#include <cstdint>

#include "boot/boot_constants.hpp"
#include "boot_shell/task_constants.hpp"

namespace boot_shell {

/// Keeps the seam that starts the task and the collaborators of the loop.
// uses-cert: stamp GOLD 42E6-2ECF-C358-2DDA
ConfirmTask::ConfirmTask(IEspTaskApi& tasks, ConfirmTaskParts parts) noexcept
    : tasks_(tasks), parts_(parts)
{
}

/// Registers the heartbeat first, so the task is never seen as missing, then
/// creates the task. A failure of either step is reported as a start failure.
// uses-cert: stamp GOLD F7A7-9AC2-5259-E9E1
std::expected<void, boot::BootError> ConfirmTask::start()
{
    const auto registered =
        parts_.monitor.registerTask(kConfirmTaskId, parts_.clock.now());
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
// uses-cert: stamp GOLD A390-FD7C-9C83-04EB
void ConfirmTask::runPeriods()
{
    while (parts_.run.keepRunning()) {
        tick();
        parts_.delay.wait(boot::kConfirmPoll);
    }
}

/// The system calls the entry with the task as its context. When the loop
/// ends the task suspends itself: a task that returned would be deleted.
// uses-cert: stamp GOLD 195C-15DA-61E0-641F
void ConfirmTask::entry(void* context)
{
    auto* task = static_cast<ConfirmTask*>(context);
    task->runPeriods();
    task->tasks_.suspendCurrent();
}

/// One period: the heartbeat is beaten first, so that a slow decision cannot
/// look like a stuck task; then the application decides on the image.
// uses-cert: stamp GOLD A815-6695-5ED6-1D00
void ConfirmTask::tick()
{
    const core::Instant<core::ms> now = parts_.clock.now();
    static_cast<void>(parts_.monitor.beat(kConfirmTaskId, now));
    static_cast<void>(parts_.app.confirmTick(now));
}

/// The task runs the entry with this object as its context.
// uses-cert: stamp GOLD BEE3-8901-B89B-A6AE
TaskSpec ConfirmTask::spec() noexcept
{
    return TaskSpec{&ConfirmTask::entry, this, kConfirmTaskName,
                    kConfirmTaskStackBytes, kConfirmTaskPriority};
}

}  // namespace boot_shell
