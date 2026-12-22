// uses-cert: stamp-file GOLD A904-4765-A2AD-DD9F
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

/// True for the characters a passphrase may use: space to tilde.
// uses-cert: stamp GOLD 864F-1509-DABC-AFF0
bool isPrintableAscii(char character) noexcept
{
    return character >= ' ' && character <= '~';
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

/// Checks a WPA2 passphrase: its length and its characters.
// uses-cert: stamp GOLD B7EB-1ED0-A84B-3419
std::expected<void, CredError> checkPassphrase(
    std::string_view passphrase) noexcept
{
    if (passphrase.size() < kWifiPassphraseMinBytes) {
        return std::unexpected(CredError::PassphraseTooShort);
    }
    if (passphrase.size() > kWifiPassphraseMaxBytes) {
        return std::unexpected(CredError::PassphraseTooLong);
    }
    if (!std::ranges::all_of(passphrase, isPrintableAscii)) {
        return std::unexpected(CredError::PassphraseNotPrintable);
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

// uses-cert: stamp GOLD 00C8-91BF-AE33-24F5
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

// uses-cert: stamp GOLD 0B1D-79D9-13FE-C7C8
std::string_view WifiCredentials::ssid() const noexcept
{
    return ssid_;
}

// uses-cert: stamp GOLD F22A-E6BC-B148-63C2
const Secret& WifiCredentials::password() const noexcept
{
    return password_;
}

// uses-cert: stamp GOLD D57E-04EF-B276-678B
WifiCredentials::WifiCredentials(std::string ssid, Secret password) noexcept
    : ssid_(std::move(ssid)), password_(std::move(password))
{
}

}  // namespace boot
