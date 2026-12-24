// uses-cert: stamp-file GOLD 5F7F-7964-6996-C015
/// @file
/// Wi-Fi network name and passphrase, checked once when they are built.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "boot/secret.hpp"

namespace boot {

/// Reasons why a network name or a passphrase is refused.
enum class CredError {
    SsidEmpty,
    SsidTooLong,
    PassphraseTooShort,
    PassphraseTooLong,
    PassphraseNotHex,
    SsidMissing,
    PassphraseMissing,
    StoreUnavailable
};

/// Valid Wi-Fi credentials. An object exists only when both values passed
/// the rules, so every later user can rely on them.
// uses-cert: stamp GOLD A0FF-AED2-96D4-2357
class WifiCredentials {
public:
    /// Checks the network name and the password. An empty password means an
    /// open network. Otherwise it is a passphrase of any bytes within the
    /// WPA2 lengths, or a key of exactly kWifiPskHexDigits hex digits.
    [[nodiscard]] static std::expected<WifiCredentials, CredError> create(
        std::string_view ssid, std::string_view password);

    /// Network name, between one and the maximum number of bytes.
    [[nodiscard]] std::string_view ssid() const noexcept;

    /// Passphrase or hex key, which cannot be printed.
    [[nodiscard]] const Secret& password() const noexcept;

private:
    /// Builds the value from parts that were already checked.
    WifiCredentials(std::string ssid, Secret password) noexcept;

    std::string ssid_;
    Secret password_;
};

}  // namespace boot
