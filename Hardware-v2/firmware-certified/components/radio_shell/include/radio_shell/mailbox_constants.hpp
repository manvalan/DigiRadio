// uses-cert: stamp-file GOLD 72F9-7770-63C5-978C
/// @file
/// Sizes of the command mailbox of the radio task.
#pragma once

#include <cstddef>

namespace radio_shell {

/// Requests the mailbox holds, the running one included.
constexpr std::size_t kRadioQueueDepth = 4;

}  // namespace radio_shell
