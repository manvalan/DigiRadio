// uses-cert: stamp-file GOLD 7EAF-D334-602B-1A99
/// @file
/// Source of the home Wi-Fi credentials the station joins with.
#pragma once

#include <expected>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Reads the stored Wi-Fi credentials. A read changes nothing.
// uses-cert: stamp GOLD 5D5F-C400-FB5E-3479
class IWifiCredentialSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IWifiCredentialSource() = default;

    /// Valid credentials, or the reason why none are stored.
    [[nodiscard]] virtual std::expected<WifiCredentials, CredError> read()
        const = 0;
};

}  // namespace boot
