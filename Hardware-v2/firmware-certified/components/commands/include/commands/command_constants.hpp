// uses-cert: stamp-file GOLD 3E85-8A82-E5E0-DFA4
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 20;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff and AnalogAutoOff. The static checks hold the table
/// to this count.
constexpr std::size_t kBleAllowedCount = 6;

}  // namespace commands
