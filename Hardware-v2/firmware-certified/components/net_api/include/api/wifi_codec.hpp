// uses-cert: stamp-file GOLD 3CBB-A870-9014-6828
/// @file
/// JSON of the Wi-Fi routes.
#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "api/wifi_views.hpp"
#include "boot/wifi_credentials.hpp"
#include "core/quantity.hpp"

namespace api {

/// Why a provisioning body is refused.
enum class WifiProvisionError : std::uint8_t {
    InvalidJson,
    MissingField,
    InvalidSsid,
    InvalidPassword,
};

/// The credentials of {"ssid":…,"password":…}; an absent passphrase means
/// an open network.
[[nodiscard]] std::expected<boot::WifiCredentials, WifiProvisionError>
parseWifiProvision(std::string_view body);

/// The reason token of a refused provisioning body.
[[nodiscard]] std::string_view wifiProvisionErrorToken(
    WifiProvisionError error);

/// {"status":status,"reboot_in_sec":seconds}.
[[nodiscard]] std::string serializeRebootAnswer(std::string_view status,
                                                core::Delay<core::s> after);

/// {"networks":[{"ssid","rssi_dbm","auth","channel"}]}.
[[nodiscard]] std::string serializeWifiScan(const WifiScanReport& report);

}  // namespace api
