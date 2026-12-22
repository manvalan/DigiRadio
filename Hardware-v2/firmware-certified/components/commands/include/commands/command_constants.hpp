// uses-cert: stamp-file GOLD CB5A-0498-198D-82B0
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 40;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff and AnalogAutoOff. The static checks hold the table
/// to this count.
constexpr std::size_t kBleAllowedCount = 6;

}  // namespace commands
