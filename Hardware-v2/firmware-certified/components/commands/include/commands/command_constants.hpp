// uses-cert: stamp-file GOLD E4BC-CC8D-6614-965E
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 18;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart and AnalogOff. The static checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 5;

}  // namespace commands
