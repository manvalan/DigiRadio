// uses-cert: stamp-file GOLD 31A3-2757-35E0-07C6
/// @file
/// The plan of the fs task for the periodic task of the system.
#pragma once

#include "boot_shell/periodic_task.hpp"

namespace storage_shell {

/// Identity, stack, priority and pause of the fs task. Its work is a
/// storage::FsWorker.
[[nodiscard]] boot_shell::PeriodicPlan fsTaskPlan() noexcept;

}  // namespace storage_shell
