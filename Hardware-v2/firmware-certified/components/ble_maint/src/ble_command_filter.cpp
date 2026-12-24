// uses-cert: stamp-file GOLD 3757-23C7-BD52-EECC
/// @file
/// BLE command filter implementation: a single question to the registry.
#include "ble_maint/ble_command_filter.hpp"

#include "commands/command_rules.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 3CBB-2B9B-D8FD-5350
commands::Verdict BleCommandFilter::check(commands::CommandId id) const
{
    return commands::allows(id, commands::Channel::Ble);
}

}  // namespace ble_maint
