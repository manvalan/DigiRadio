// uses-cert: stamp-file GOLD 877D-05C4-A805-26D2
/// @file
/// Identity, stack and priority of the confirm task.
#pragma once

#include <cstdint>

#include "boot/boot_constants.hpp"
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

/// Name of the Wi-Fi sampling task in the logs.
constexpr char kWifiTaskName[] = "wifi_task";

/// Stack of the Wi-Fi sampling task, in words of the target.
constexpr std::uint32_t kWifiTaskStackWords = 3072;

/// Scheduling priority of the Wi-Fi sampling task: the same as the confirm
/// task, above the idle work, below the Wi-Fi and HTTP tasks of the system.
constexpr std::uint32_t kWifiTaskPriority = 5;

/// Identity under which the Wi-Fi sampling task beats in the heartbeat
/// monitor.
constexpr boot::TaskId kWifiTaskId = static_cast<boot::TaskId>(2);

/// Period at which the Wi-Fi link is sampled, in milliseconds.
constexpr std::uint32_t kWifiSamplePeriodMs = 1000;

static_assert(kWifiSamplePeriodMs < boot::kHeartbeatTimeoutMs,
              "the Wi-Fi task must beat well inside the heartbeat timeout");

}  // namespace boot_shell
