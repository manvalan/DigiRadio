// uses-cert: stamp-file GOLD A4B0-9A39-2C75-D898
/// @file
/// Sizes of the command mailbox of the radio task.
#pragma once

#include <cstddef>

namespace radio_shell {

/// Requests the mailbox holds, the running one included.
constexpr std::size_t kRadioQueueDepth = 4;

}  // namespace radio_shell
