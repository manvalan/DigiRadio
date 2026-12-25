// uses-cert: stamp-file GOLD 8ADE-639A-101F-F508
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 44;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, AnalogOff, AnalogAutoOff, BtStatus and BtPair. The static
/// checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 8;

/// Number of commands the BOOT button gives: AnalogOn and AnalogOff.
constexpr std::size_t kButtonAllowedCount = 2;

}  // namespace commands
