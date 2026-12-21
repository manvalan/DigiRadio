// uses-cert: stamp-file GOLD 701E-4F5D-8213-8225
/// @file
/// Identity, stack and priority of the confirm task.
#pragma once

#include <cstdint>

#include "boot/heartbeat_monitor.hpp"

namespace boot_shell {

/// Name of the confirm task in the logs.
constexpr char kConfirmTaskName[] = "confirm_task";

/// Stack of the confirm task, in words of the target.
constexpr std::uint32_t kConfirmTaskStackWords = 4096;

/// Scheduling priority of the confirm task: above the idle work, below the
/// Wi-Fi and HTTP tasks of the system.
constexpr std::uint32_t kConfirmTaskPriority = 5;

/// Identity under which the confirm task beats in the heartbeat monitor.
constexpr boot::TaskId kConfirmTaskId = static_cast<boot::TaskId>(1);

}  // namespace boot_shell
