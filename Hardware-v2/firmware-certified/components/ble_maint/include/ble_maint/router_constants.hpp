// uses-cert: stamp-file GOLD D8A5-3E27-010A-28DA
/// @file
/// Error codes of the command router of the maintenance BLE.
#pragma once

namespace ble_maint {

/// Error code: the BLE channel does not admit the command.
constexpr char kErrorCommandDenied[] = "command_denied";

/// Error code: the command is admitted but has no handler on this build.
constexpr char kErrorNotAvailable[] = "not_available";

/// Error code: the credentials broke the rules of the Wi-Fi credentials.
constexpr char kErrorWifiInvalid[] = "wifi_invalid";

}  // namespace ble_maint
