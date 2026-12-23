// uses-cert: stamp-file GOLD D7B6-E6CC-767C-A818
/// @file
/// The values of the fs task, and the margin of its heartbeat.
#include "storage_shell/fs_task_plan.hpp"

#include "boot/boot_constants.hpp"
#include "storage/fs_task_constants.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

static_assert(kBlockEraseWorstMs + kFormatYieldMs +
                      storage::kFsQueueWait.value() +
                      storage::kFsRoundPause.value() <
                  boot::kHeartbeatTimeout.value() / 2,
              "a format must beat well inside the heartbeat timeout");

// uses-cert: stamp GOLD B0FF-5EB4-DF12-9627
boot_shell::PeriodicPlan fsTaskPlan() noexcept
{
    return boot_shell::PeriodicPlan{boot::TaskId::Fs, kFsTaskName,
                                    kFsTaskStackBytes, kFsTaskPriority,
                                    storage::kFsRoundPause};
}

}  // namespace storage_shell
