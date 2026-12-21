// uses-cert: stamp-file GOLD AA10-329C-CDCA-D8BE
/// @file
/// BLE command filter implementation: a single question to the registry.
#include "ble_maint/ble_command_filter.hpp"

#include "commands/command_rules.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD CDD0-A306-FB6D-9D2A
commands::Verdict BleCommandFilter::check(commands::CommandId id) const
{
    return commands::allows(id, commands::Channel::Ble);
}

}  // namespace ble_maint
