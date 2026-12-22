// uses-cert: stamp-file GOLD 6F74-A88D-C332-847C
/// @file
/// Rules of the Wi-Fi network name and password.

#include "boot/wifi_credentials.hpp"

#include <algorithm>
#include <cctype>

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

/// True for a hexadecimal digit, in either case.
// uses-cert: stamp GOLD 0636-41BB-377E-8DB2
bool isHexDigit(char character) noexcept
{
    return std::isxdigit(static_cast<unsigned char>(character)) != 0;
}

/// Checks a text as long as a pre-shared key: hex digits only.
// uses-cert: stamp GOLD 48C9-A325-B5F6-B9B2
std::expected<void, CredError> checkHexKey(std::string_view key) noexcept
{
    if (!std::ranges::all_of(key, isHexDigit)) {
        return std::unexpected(CredError::PassphraseNotHex);
    }
    return {};
}

/// Checks a WPA2 passphrase: only its length, as any byte is allowed.
// uses-cert: stamp GOLD 704F-C3C4-1D5F-6C31
std::expected<void, CredError> checkPassphrase(
    std::string_view passphrase) noexcept
{
    if (passphrase.size() < kWifiPassphraseMinBytes) {
        return std::unexpected(CredError::PassphraseTooShort);
    }
    if (passphrase.size() > kWifiPassphraseMaxBytes) {
        return std::unexpected(CredError::PassphraseTooLong);
    }
    return {};
}

/// Checks the password: empty for an open network, a hex key when it is as
/// long as one, else a passphrase.
// uses-cert: stamp GOLD B081-70B8-69C9-7A7A
std::expected<void, CredError> checkPassword(
    std::string_view password) noexcept
{
    if (password.empty()) {
        return {};
    }
    if (password.size() == kWifiPskHexDigits) {
        return checkHexKey(password);
    }
    return checkPassphrase(password);
}

}  // namespace

// uses-cert: stamp GOLD E079-F48A-06CE-072B
std::expected<WifiCredentials, CredError> WifiCredentials::create(
    std::string_view ssid, std::string_view password)
{
    if (auto checked = checkSsid(ssid); !checked) {
        return std::unexpected(checked.error());
    }
    if (auto checked = checkPassword(password); !checked) {
        return std::unexpected(checked.error());
    }
    return WifiCredentials(std::string(ssid), Secret(std::string(password)));
}

// uses-cert: stamp GOLD 361D-1276-D261-6CE2
std::string_view WifiCredentials::ssid() const noexcept
{
    return ssid_;
}

// uses-cert: stamp GOLD 63BF-A33A-E6F0-4EC8
const Secret& WifiCredentials::password() const noexcept
{
    return password_;
}

// uses-cert: stamp GOLD 1444-8A6E-5167-56D1
WifiCredentials::WifiCredentials(std::string ssid, Secret password) noexcept
    : ssid_(std::move(ssid)), password_(std::move(password))
{
}

}  // namespace boot
