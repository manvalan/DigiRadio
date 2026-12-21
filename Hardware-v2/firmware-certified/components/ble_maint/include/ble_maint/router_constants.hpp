// uses-cert: stamp-file GOLD FA6A-96AA-510A-D5CB
/// @file
/// Error codes of the command router of the maintenance BLE.
#pragma once

namespace ble_maint {

/// Error code: the BLE channel does not admit the command.
constexpr char kErrorCommandDenied[] = "command_denied";

/// Error code: the command is admitted but has no handler on this build.
constexpr char kErrorNotAvailable[] = "not_available";

}  // namespace ble_maint
