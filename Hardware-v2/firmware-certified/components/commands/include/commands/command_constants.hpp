// uses-cert: stamp-file GOLD AE5D-4FDD-1ABA-BE36
/// @file
/// Sizes of the command registry, fixed by the command list.
#pragma once

#include <cstddef>

namespace commands {

/// Number of commands in CommandId, one row of the rule table each.
constexpr std::size_t kCommandCount = 10;

/// Number of commands the BLE channel admits: Status, Diag, WifiSet and
/// SafeRestart. The static checks hold the table to this count.
constexpr std::size_t kBleAllowedCount = 4;

}  // namespace commands
