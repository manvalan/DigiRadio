// uses-cert: stamp-file GOLD CE3A-E69F-9D39-84B9
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 12;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet,
/// SafeRestart, BtStatus and BtPair. The static checks hold the table to
/// this count.
constexpr std::size_t kBleAllowedCount = 6;

}  // namespace commands
