// uses-cert: stamp-file GOLD D232-AF77-0235-B7B3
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
// uses-cert: stamp GOLD 4B65-BDB3-94C2-8B0F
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
// uses-cert: stamp GOLD D9DE-6792-3C70-84CA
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
// uses-cert: stamp GOLD 6E0F-2DD0-11BD-2C6A
WifiProvisionError errorOf(boot::CredError error)
{
    const bool name = error == boot::CredError::SsidEmpty ||
                      error == boot::CredError::SsidTooLong;
    return name ? WifiProvisionError::InvalidSsid
                : WifiProvisionError::InvalidPassword;
}

/// The credentials of the two members of a body.
// uses-cert: stamp GOLD 5762-43BF-9D21-1CFE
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
// uses-cert: stamp GOLD E27E-6171-4216-4284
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

// uses-cert: stamp GOLD F5AD-FF0A-1DAB-D8CE
std::expected<boot::WifiCredentials, WifiProvisionError> parseWifiProvision(
    std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(WifiProvisionError::InvalidJson);
    }
    return credentialsOf(*object);
}

// uses-cert: stamp GOLD 1431-B72C-FBC3-90C4
std::string_view wifiProvisionErrorToken(WifiProvisionError error)
{
    return kProvisionTokens[std::to_underlying(error)];
}

// uses-cert: stamp GOLD BA3E-6DB9-5218-9672
std::string serializeRebootAnswer(std::string_view status,
                                  core::Delay<core::s> after)
{
    JsonBuilder body;
    body.addText(keys::kStatus, status);
    body.addSigned(keys::kRebootInSec, after.value());
    return body.str();
}

// uses-cert: stamp GOLD F1CD-31DB-5208-B770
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
