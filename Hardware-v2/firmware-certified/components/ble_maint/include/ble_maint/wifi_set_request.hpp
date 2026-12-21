// uses-cert: stamp-file GOLD 819A-311F-4C24-1B43
/// @file
/// The Wi-Fi settings request of the maintenance link: the network name and
/// the passphrase, checked once, by the same rules as every other source.
#pragma once

#include <expected>
#include <optional>
#include <string_view>

#include "boot/wifi_credentials.hpp"

namespace ble_maint {

/// Why a Wi-Fi settings request is refused. The values carry no text, so
/// no error can leak what the sender wrote.
enum class WifiSetError {
    /// Not a flat JSON object with the two known keys.
    Malformed,
    /// The key "ssid" is missing.
    MissingSsid,
    /// The key "password" is missing.
    MissingPassphrase,
    /// Both keys are there, but boot::WifiCredentials refuses the values.
    Rejected,
};

/// The reason of a refusal, with the credential rule that refused the
/// values when the request was well formed.
// uses-cert: stamp GOLD 9BCC-7CC7-443F-054E
struct WifiSetFailure {
    /// Why the request was refused.
    WifiSetError error;
    /// The rule of boot::WifiCredentials, set only for Rejected.
    std::optional<boot::CredError> rejection;
};

/// Turns `{"ssid":"..","password":".."}` into valid credentials. The length
/// rules are the ones of boot::WifiCredentials, not repeated here.
[[nodiscard]] std::expected<boot::WifiCredentials, WifiSetFailure>
parseWifiSet(std::string_view json);

}  // namespace ble_maint
