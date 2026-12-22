// uses-cert: stamp-file GOLD 16F9-3097-BD6A-1D66
/// @file
/// Identity, stack and priority of the radio task.
#pragma once

#include <cstdint>

#include "boot/heartbeat_monitor.hpp"

namespace radio_shell {

/// Name of the radio task in the logs.
constexpr char kRadioTaskName[] = "radio_task";

/// Stack of the radio task, in bytes in ESP-IDF.
constexpr std::uint32_t kRadioTaskStackBytes = 12288;

/// Priority of the radio task: below the Wi-Fi and confirm tasks.
constexpr std::uint32_t kRadioTaskPriority = 4;

/// Identity of the radio task in the heartbeat monitor.
constexpr boot::TaskId kRadioTaskId = static_cast<boot::TaskId>(4);

}  // namespace radio_shell
