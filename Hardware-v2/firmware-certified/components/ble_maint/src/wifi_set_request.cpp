// uses-cert: stamp-file GOLD 236D-1233-99DE-71F9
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

/// Value of the key, or nothing when the request has no such key.
// uses-cert: stamp GOLD D1B4-4F16-6117-F1E1
const std::string* valueOf(const std::vector<JsonField>& fields,
                           std::string_view key)
{
    const auto found = std::find_if(
        fields.begin(), fields.end(),
        [key](const JsonField& field) { return field.key == key; });
    return found == fields.end() ? nullptr : &found->value;
}

}  // namespace

// uses-cert: stamp GOLD 7464-1FE9-95BD-6312
std::expected<boot::WifiCredentials, WifiSetFailure> parseWifiSet(
    std::string_view json)
{
    const auto fields = parseFlatObject(json);
    if (!fields || !onlyKnownKeys(*fields)) {
        return refusal(WifiSetError::Malformed);
    }
    const std::string* ssid = valueOf(*fields, kSsidKey);
    const std::string* password = valueOf(*fields, kPasswordKey);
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
