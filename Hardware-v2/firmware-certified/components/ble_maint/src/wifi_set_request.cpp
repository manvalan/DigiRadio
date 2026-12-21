// uses-cert: stamp-file GOLD 13F9-D3AD-0347-039E
/// @file
/// Wi-Fi settings request: flat JSON in, boot::WifiCredentials out.

#include "ble_maint/wifi_set_request.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "ble_maint/flat_json.hpp"

namespace ble_maint {

namespace {

/// Key of the network name in the request.
constexpr std::string_view kSsidKey = "ssid";

/// Key of the passphrase in the request.
constexpr std::string_view kPasswordKey = "password";

/// A refusal that has no credential rule behind it.
// uses-cert: stamp GOLD 0D60-4ED7-773F-3C1F
std::unexpected<WifiSetFailure> refusal(WifiSetError error)
{
    return std::unexpected(WifiSetFailure{error, std::nullopt});
}

/// True when every key of the request is one of the two known keys.
// uses-cert: stamp GOLD E25C-540A-4D54-2ADF
bool onlyKnownKeys(const std::vector<JsonField>& fields)
{
    return std::all_of(fields.begin(), fields.end(), [](const JsonField& f) {
        return f.key == kSsidKey || f.key == kPasswordKey;
    });
}

}  // namespace

// uses-cert: stamp GOLD 88E0-9832-0E2A-CE28
std::expected<boot::WifiCredentials, WifiSetFailure> parseWifiSet(
    std::string_view json)
{
    const auto fields = parseFlatObject(json);
    if (!fields || !onlyKnownKeys(*fields)) {
        return refusal(WifiSetError::Malformed);
    }
    const std::string* ssid = findValue(*fields, kSsidKey);
    const std::string* password = findValue(*fields, kPasswordKey);
    if (ssid == nullptr) {
        return refusal(WifiSetError::MissingSsid);
    }
    if (password == nullptr) {
        return refusal(WifiSetError::MissingPassphrase);
    }
    auto credentials = boot::WifiCredentials::create(*ssid, *password);
    if (!credentials) {
        return std::unexpected(
            WifiSetFailure{WifiSetError::Rejected, credentials.error()});
    }
    return std::move(*credentials);
}

}  // namespace ble_maint
