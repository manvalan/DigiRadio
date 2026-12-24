// uses-cert: stamp-file GOLD 8D8B-17D1-1031-F25F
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
// uses-cert: stamp GOLD E518-56CC-B37A-E2C8
std::unexpected<WifiSetFailure> refusal(WifiSetError error)
{
    return std::unexpected(WifiSetFailure{error, std::nullopt});
}

/// True when every key of the request is one of the two known keys.
// uses-cert: stamp GOLD A28F-047B-191F-C7EF
bool onlyKnownKeys(const std::vector<JsonField>& fields)
{
    return std::all_of(fields.begin(), fields.end(), [](const JsonField& f) {
        return f.key == kSsidKey || f.key == kPasswordKey;
    });
}

}  // namespace

// uses-cert: stamp GOLD 0F57-37A6-8FAE-9D9E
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
