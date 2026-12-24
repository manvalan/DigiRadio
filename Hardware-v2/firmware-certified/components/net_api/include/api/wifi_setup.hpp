// uses-cert: stamp-file GOLD 48ED-E163-760E-51CC
/// @file
/// Port to the stored Wi-Fi credentials, given by the owner of the Wi-Fi.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "boot/wifi_credentials.hpp"

namespace api {

/// Changes the credentials the radio joins its network with. Every method
/// answers within kPortReplyTimeoutMs and never logs the passphrase.
// uses-cert: stamp GOLD FBF8-1FAC-3FD8-CAB7
class IWifiSetup {
public:
    /// Lets the concrete port release its resources.
    virtual ~IWifiSetup() = default;

    /// Replaces the stored credentials; the old ones stay when it fails.
    [[nodiscard]] virtual std::expected<void, PortFailure> store(
        const boot::WifiCredentials& credentials) = 0;

    /// Erases the stored credentials.
    [[nodiscard]] virtual std::expected<void, PortFailure> forget() = 0;
};

}  // namespace api
