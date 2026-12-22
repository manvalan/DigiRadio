// uses-cert: stamp-file GOLD ADEF-48F3-EB33-D160
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 21;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff and AnalogAutoOff. The static checks hold the table
/// to this count.
constexpr std::size_t kBleAllowedCount = 6;

}  // namespace commands
