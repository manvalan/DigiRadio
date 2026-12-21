// uses-cert: stamp-file GOLD 97CF-0DEC-B061-7234
/// @file
/// Filter of the commands the maintenance BLE channel may run.
#pragma once

#include "commands/command_rules.hpp"

namespace ble_maint {

/// Answers whether a command may run over the maintenance BLE. The rule table
/// lives in the commands registry; this class only fixes the channel to BLE,
/// so that no caller can ask for another channel by mistake.
// uses-cert: stamp GOLD 1377-70BB-8633-711F
class BleCommandFilter {
public:
    /// Verdict of the BLE channel for the command; unknown ids are denied.
    commands::Verdict check(commands::CommandId id) const;
};

}  // namespace ble_maint
