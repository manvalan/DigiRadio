// uses-cert: stamp-file GOLD 5E71-BAB7-EE03-E103
/// @file
/// Identity, stack and priority of the long worker task.
#pragma once

#include <cstdint>

namespace net_shell {

/// Name of the long worker task in the logs.
constexpr char kLongTaskName[] = "long_task";

/// Stack of the long worker task, in bytes in ESP-IDF.
constexpr std::uint32_t kLongTaskStackBytes = 8192;

/// Priority of the long worker task, below the Wi-Fi and HTTP tasks, so
/// that health is served while a long operation runs.
constexpr std::uint32_t kLongTaskPriority = 4;

}  // namespace net_shell
