// uses-cert: stamp-file GOLD AD27-4B40-9AEE-0874
/// @file
/// Place where new Wi-Fi credentials are kept.
#pragma once

#include <expected>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Stores valid Wi-Fi credentials, all or nothing.
// uses-cert: stamp GOLD 85D1-9F8D-F0E4-02C2
class IWifiCredentialSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IWifiCredentialSink() = default;

    /// Replaces the stored credentials; the old ones stay when it fails.
    [[nodiscard]] virtual std::expected<void, CredError> save(
        const WifiCredentials& credentials) = 0;
};

}  // namespace boot
