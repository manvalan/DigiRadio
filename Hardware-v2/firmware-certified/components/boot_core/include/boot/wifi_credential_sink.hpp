// uses-cert: stamp-file GOLD 9EF7-399F-BBE4-9955
/// @file
/// Place where new Wi-Fi credentials are kept.
#pragma once

#include <expected>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Stores valid Wi-Fi credentials, all or nothing.
// uses-cert: stamp GOLD F90F-C901-4816-666A
class IWifiCredentialSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~IWifiCredentialSink() = default;

    /// Replaces the stored credentials; the old ones stay when it fails.
    [[nodiscard]] virtual std::expected<void, CredError> save(
        const WifiCredentials& credentials) = 0;
};

}  // namespace boot
