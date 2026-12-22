// uses-cert: stamp-file GOLD CEA0-29A5-3852-AF5D
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 29;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff, AnalogAutoOff, BtStatus and BtPair. The static
/// checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 8;

}  // namespace commands
