// uses-cert: stamp-file GOLD 73DF-FC03-3028-C44E
/// @file
/// Source of the home Wi-Fi credentials the station joins with.
#pragma once

#include <expected>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Reads the stored Wi-Fi credentials. A read changes nothing.
// uses-cert: stamp GOLD 19BF-32BE-A7F9-2BEA
class IWifiCredentialSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IWifiCredentialSource() = default;

    /// Valid credentials, or the reason why none are stored.
    [[nodiscard]] virtual std::expected<WifiCredentials, CredError> read()
        const = 0;
};

}  // namespace boot
