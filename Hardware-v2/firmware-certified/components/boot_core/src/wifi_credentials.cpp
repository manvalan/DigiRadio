// uses-cert: stamp-file GOLD ADCE-C488-6AEE-4FF3
/// @file
/// Rules of the Wi-Fi network name and password.

#include "boot/wifi_credentials.hpp"

#include <algorithm>
#include <cctype>

#include "boot/wifi_constants.hpp"

namespace boot {

namespace {

/// Checks that the network name has between one and the maximum bytes.
// uses-cert: stamp GOLD 70E9-DCC6-F9DD-37A4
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
// uses-cert: stamp GOLD 9196-509B-B4EC-7762
bool isHexDigit(char character) noexcept
{
    return std::isxdigit(static_cast<unsigned char>(character)) != 0;
}

/// Checks a text as long as a pre-shared key: hex digits only.
// uses-cert: stamp GOLD 763F-C774-BF4B-632B
std::expected<void, CredError> checkHexKey(std::string_view key) noexcept
{
    if (!std::ranges::all_of(key, isHexDigit)) {
        return std::unexpected(CredError::PassphraseNotHex);
    }
    return {};
}

/// Checks a WPA2 passphrase: only its length, as any byte is allowed.
// uses-cert: stamp GOLD 93C0-1F97-CAF4-6BC2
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
// uses-cert: stamp GOLD 8957-526C-8434-B9FB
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

// uses-cert: stamp GOLD 0A84-6420-EE62-CE49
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

// uses-cert: stamp GOLD 00AC-7FA3-762D-EB0A
std::string_view WifiCredentials::ssid() const noexcept
{
    return ssid_;
}

// uses-cert: stamp GOLD 1792-C8B0-2F33-0886
const Secret& WifiCredentials::password() const noexcept
{
    return password_;
}

// uses-cert: stamp GOLD DB55-1CCA-49A7-AC6C
WifiCredentials::WifiCredentials(std::string ssid, Secret password) noexcept
    : ssid_(std::move(ssid)), password_(std::move(password))
{
}

}  // namespace boot
