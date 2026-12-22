// uses-cert: stamp-file GOLD 8C86-678D-C18F-00D8
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 28;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff and AnalogAutoOff. The static checks hold the table
/// to this count.
constexpr std::size_t kBleAllowedCount = 6;

}  // namespace commands
