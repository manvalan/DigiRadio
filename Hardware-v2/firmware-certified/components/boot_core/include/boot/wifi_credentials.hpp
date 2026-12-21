// uses-cert: stamp-file GOLD 6A86-2821-BBB0-B64B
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
    SsidMissing,
    PassphraseMissing,
    StoreUnavailable
};

/// Valid Wi-Fi credentials. An object exists only when both values passed
/// the length rules, so every later user can rely on them.
// uses-cert: stamp GOLD 8651-A9AF-E1FC-2715
class WifiCredentials {
public:
    /// Checks the network name and the passphrase. An empty passphrase
    /// means an open network; otherwise the WPA2 length rules apply.
    [[nodiscard]] static std::expected<WifiCredentials, CredError> create(
        std::string_view ssid, std::string_view password);

    /// Network name, between one and the maximum number of bytes.
    [[nodiscard]] std::string_view ssid() const noexcept;

    /// Passphrase, which cannot be printed.
    [[nodiscard]] const Secret& password() const noexcept;

private:
    /// Builds the value from parts that were already checked.
    WifiCredentials(std::string ssid, Secret password) noexcept;

    std::string ssid_;
    Secret password_;
};

}  // namespace boot
