// uses-cert: stamp-file GOLD 2B7A-A918-1D48-8D8B
/// @file
/// JSON of the Wi-Fi routes.

#include "api/wifi_codec.hpp"

#include <array>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {

namespace {

/// Reasons, in the order of WifiProvisionError.
constexpr auto kProvisionTokens = std::to_array<std::string_view>(
    {tokens::kInvalidJson, tokens::kMissingField, tokens::kInvalidSsid,
     tokens::kInvalidPassword});

/// The network name member.
// uses-cert: stamp GOLD 0D4C-F05E-95F9-D298
std::expected<std::string, WifiProvisionError> ssidOf(const JsonObject& body)
{
    auto ssid = body.text(keys::kSsid);
    if (ssid) {
        return std::move(*ssid);
    }
    return std::unexpected(ssid.error() == ApiError::MissingField
                               ? WifiProvisionError::MissingField
                               : WifiProvisionError::InvalidSsid);
}

/// The passphrase member, empty when absent.
// uses-cert: stamp GOLD A8ED-102B-9DEA-605B
std::expected<std::string, WifiProvisionError> passwordOf(
    const JsonObject& body)
{
    auto password = body.text(keys::kPassword);
    if (password) {
        return std::move(*password);
    }
    if (password.error() == ApiError::MissingField) {
        return std::string();
    }
    return std::unexpected(WifiProvisionError::InvalidPassword);
}

/// The reason of credentials the rules refuse.
// uses-cert: stamp GOLD 45C8-4606-5AC8-7EA0
WifiProvisionError errorOf(boot::CredError error)
{
    const bool name = error == boot::CredError::SsidEmpty ||
                      error == boot::CredError::SsidTooLong;
    return name ? WifiProvisionError::InvalidSsid
                : WifiProvisionError::InvalidPassword;
}

/// The credentials of the two members of a body.
// uses-cert: stamp GOLD CBEF-CC85-CBF8-7067
std::expected<boot::WifiCredentials, WifiProvisionError> credentialsOf(
    const JsonObject& body)
{
    const auto ssid = ssidOf(body);
    if (!ssid) {
        return std::unexpected(ssid.error());
    }
    const auto password = passwordOf(body);
    if (!password) {
        return std::unexpected(password.error());
    }
    return boot::WifiCredentials::create(*ssid, *password)
        .transform_error(errorOf);
}

/// One network of the list.
// uses-cert: stamp GOLD 7A4C-AEE9-B19C-3144
JsonBuilder networkOf(const WifiNetworkView& network)
{
    JsonBuilder entry;
    entry.addText(keys::kSsid, network.ssid);
    entry.addSigned(keys::kRssiDbm, network.rssi.value());
    entry.addText(keys::kAuth, kWifiSecurityWords[std::to_underlying(
                                   network.security)]);
    entry.addUnsigned(keys::kChannel, network.channel.value());
    return entry;
}

}  // namespace

// uses-cert: stamp GOLD DB5F-EA21-1AF6-E082
std::expected<boot::WifiCredentials, WifiProvisionError> parseWifiProvision(
    std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(WifiProvisionError::InvalidJson);
    }
    return credentialsOf(*object);
}

// uses-cert: stamp GOLD D53A-C1B6-6017-86AD
std::string_view wifiProvisionErrorToken(WifiProvisionError error)
{
    return kProvisionTokens[std::to_underlying(error)];
}

// uses-cert: stamp GOLD D576-C7FC-7032-86F7
std::string serializeRebootAnswer(std::string_view status,
                                  core::Delay<core::s> after)
{
    JsonBuilder body;
    body.addText(keys::kStatus, status);
    body.addSigned(keys::kRebootInSec, after.value());
    return body.str();
}

// uses-cert: stamp GOLD E927-8A1E-740A-5EB0
std::string serializeWifiScan(const WifiScanReport& report)
{
    JsonArrayBuilder list;
    for (const WifiNetworkView& network : report.networks) {
        list.addObject(networkOf(network));
    }
    JsonBuilder body;
    body.addArray(keys::kNetworks, list);
    return body.str();
}

}  // namespace api
