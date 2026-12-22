// uses-cert: stamp-file GOLD 7367-F386-4EBB-A6D8
/// @file
/// ESP-IDF implementation of the Wi-Fi station seam. Compiled for the target
/// only.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "boot_shell/esp_wifi_api.hpp"

namespace boot_shell {

/// Drives the ESP-IDF Wi-Fi station. It registers no event handler: the
/// link is read by the caller, through the address.
// uses-cert: stamp GOLD FD1A-1EC8-499F-3056
class IdfWifiApi final : public IEspWifiApi {
public:
    /// Creates the station interface and starts the station mode, keeping
    /// an access point already on.
    [[nodiscard]] EspResult<void> startStation() override;

    /// Sets the maximum transmit power, in quarter dBm units.
    [[nodiscard]] EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) override;

    /// Stores the network name and the passphrase for the next join.
    [[nodiscard]] EspResult<void> configure(
        std::string_view ssid, std::string_view password) override;

    /// Starts a join with the stored settings, now.
    [[nodiscard]] EspResult<void> join() override;

    /// Dotted IPv4 address of the station; empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;
};

}  // namespace boot_shell
