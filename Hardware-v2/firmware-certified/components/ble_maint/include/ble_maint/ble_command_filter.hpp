// uses-cert: stamp-file GOLD 96A3-D5DA-FC73-C3B0
/// @file
/// Filter of the commands the maintenance BLE channel may run.
#pragma once

#include "commands/command_rules.hpp"

namespace ble_maint {

/// Answers whether a command may run over the maintenance BLE. The rule table
/// lives in the commands registry; this class only fixes the channel to BLE,
/// so that no caller can ask for another channel by mistake.
// uses-cert: stamp GOLD 4999-5968-E1DF-EE5A
class BleCommandFilter {
public:
    /// Verdict of the BLE channel for the command; unknown ids are denied.
    commands::Verdict check(commands::CommandId id) const;
};

}  // namespace ble_maint
