// uses-cert: stamp-file GOLD 6A0A-B7BA-66DB-043A
/// @file
/// Identity, stack and priority of the long worker task.
#pragma once

#include <cstdint>

namespace net_shell {

/// Name of the long worker task in the logs.
constexpr char kLongTaskName[] = "long_task";

/// Stack of the long worker task, in bytes in ESP-IDF. It also runs the read
/// of the release site: the TLS handshake with the IDF bundle does not fit
/// in 4 KB, and the confirm task had 10240 for it.
constexpr std::uint32_t kLongTaskStackBytes = 10240;

/// Priority of the long worker task, below the Wi-Fi and HTTP tasks, so
/// that health is served while a long operation runs.
constexpr std::uint32_t kLongTaskPriority = 4;

}  // namespace net_shell
