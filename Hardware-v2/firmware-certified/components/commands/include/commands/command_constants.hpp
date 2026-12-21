// uses-cert: stamp-file GOLD 7E67-E629-3FDC-CC06
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 16;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet and
/// SafeRestart. The static checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 4;

}  // namespace commands
