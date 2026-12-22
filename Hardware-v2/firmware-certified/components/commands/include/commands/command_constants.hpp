// uses-cert: stamp-file GOLD D540-EF57-D8B0-32DC
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 22;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff, AnalogAutoOff, BtStatus and BtPair. The static
/// checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 8;

}  // namespace commands
