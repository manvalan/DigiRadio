// uses-cert: stamp-file GOLD B5C1-E9C0-9BFF-65C7
/// @file
/// Length rules of the Wi-Fi network name and passphrase.

#include "boot/wifi_credentials.hpp"

#include "boot/wifi_constants.hpp"

namespace boot {

namespace {

/// Checks that the network name has between one and the maximum bytes.
// uses-cert: stamp GOLD AA02-AA38-A2C0-DE94
std::expected<void, CredError> checkSsid(std::string_view ssid) noexcept
{
    if (ssid.empty()) {
        return std::unexpected(CredError::SsidEmpty);
    }
    if (ssid.size() > kWifiSsidMaxBytes) {
        return std::unexpected(CredError::SsidTooLong);
    }
    return {};
}

/// Checks that the passphrase is empty (open network) or WPA2-sized.
// uses-cert: stamp GOLD 924A-DA73-FFF4-E68F
std::expected<void, CredError> checkPassphrase(
    std::string_view passphrase) noexcept
{
    if (passphrase.empty()) {
        return {};
    }
    if (passphrase.size() < kWifiPassphraseMinBytes) {
        return std::unexpected(CredError::PassphraseTooShort);
    }
    if (passphrase.size() > kWifiPassphraseMaxBytes) {
        return std::unexpected(CredError::PassphraseTooLong);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 3BB6-C57E-47AD-5439
std::expected<WifiCredentials, CredError> WifiCredentials::create(
    std::string_view ssid, std::string_view password)
{
    if (auto checked = checkSsid(ssid); !checked) {
        return std::unexpected(checked.error());
    }
    if (auto checked = checkPassphrase(password); !checked) {
        return std::unexpected(checked.error());
    }
    return WifiCredentials(std::string(ssid), Secret(std::string(password)));
}

// uses-cert: stamp GOLD 1C5C-25FE-8145-D5F5
std::string_view WifiCredentials::ssid() const noexcept
{
    return ssid_;
}

// uses-cert: stamp GOLD D95E-FCEA-F784-F7B2
const Secret& WifiCredentials::password() const noexcept
{
    return password_;
}

// uses-cert: stamp GOLD C85E-B702-B027-9D57
WifiCredentials::WifiCredentials(std::string ssid, Secret password) noexcept
    : ssid_(std::move(ssid)), password_(std::move(password))
{
}

}  // namespace boot
