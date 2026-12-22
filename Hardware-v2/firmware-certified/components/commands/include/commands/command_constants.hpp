// uses-cert: stamp-file GOLD 6B76-14D2-D4B8-5C6C
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 31;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff, AnalogAutoOff, BtStatus and BtPair. The static
/// checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 8;

}  // namespace commands
