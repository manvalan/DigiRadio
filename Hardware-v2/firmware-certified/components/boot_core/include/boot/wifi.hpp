// uses-cert: stamp-file GOLD 1E9F-D78D-05A8-2E15
/// @file
/// Interface of the Wi-Fi station that joins the home network.
#pragma once

#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// Wi-Fi station. connect() starts a join and reports only whether the
/// request was accepted; isConnected() tells whether the join succeeded.
// uses-cert: stamp GOLD A788-5506-09A6-86F0
class IWifi {
public:
    /// Lets the concrete station release its resources.
    virtual ~IWifi() = default;

    /// Starts joining the network with the given credentials.
    [[nodiscard]] virtual std::expected<void, BootError> connect(
        const WifiCredentials& credentials) = 0;

    /// True while the station holds a connection to the network.
    [[nodiscard]] virtual bool isConnected() const = 0;

    /// Dotted IPv4 address of the station, empty when not connected.
    [[nodiscard]] virtual std::string ipAddress() const = 0;
};

}  // namespace boot
