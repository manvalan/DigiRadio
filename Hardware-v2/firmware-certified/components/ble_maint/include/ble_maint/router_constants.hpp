// uses-cert: stamp-file GOLD A382-44E7-31AF-7D8A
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

/// Error code: the flash is being written, nothing can be stored now. The
/// same code as the HTTP answers.
constexpr char kErrorBusy[] = "busy";

}  // namespace ble_maint
