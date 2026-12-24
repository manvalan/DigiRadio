// uses-cert: stamp-file GOLD A87F-52FA-63DD-D70C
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

// uses-cert: stamp GOLD 229B-0C00-22D5-7BA5
boot_shell::PeriodicPlan fsTaskPlan() noexcept
{
    return boot_shell::PeriodicPlan{boot::TaskId::Fs, kFsTaskName,
                                    kFsTaskStackBytes, kFsTaskPriority,
                                    storage::kFsRoundPause};
}

}  // namespace storage_shell
