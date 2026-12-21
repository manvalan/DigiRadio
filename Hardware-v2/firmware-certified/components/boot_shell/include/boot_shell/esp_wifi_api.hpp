// uses-cert: stamp-file GOLD 070F-3740-7752-0CF5
/// @file
/// Seam over the ESP-IDF Wi-Fi station calls. Each method forwards one call
/// (or a fixed pair of calls); the decisions live in the classes that use it.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "boot_shell/esp_values.hpp"
#include "boot_shell/wifi_link_listener.hpp"

namespace boot_shell {

/// The Wi-Fi station of the board. Only values of this project cross it.
// uses-cert: stamp GOLD EDC2-671D-B296-190B
class IEspWifiApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspWifiApi() = default;

    /// Starts the network interface and the station mode. Called once.
    [[nodiscard]] virtual EspResult<void> startStation() = 0;

    /// Sets the maximum transmit power, in quarter dBm units.
    [[nodiscard]] virtual EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) = 0;

    /// Stores the network name and the passphrase for the next join.
    [[nodiscard]] virtual EspResult<void> configure(
        std::string_view ssid, std::string_view password) = 0;

    /// Starts a join with the stored settings, now.
    [[nodiscard]] virtual EspResult<void> join() = 0;

    /// Starts a join with the stored settings after the given delay, without
    /// blocking the caller and without polling.
    [[nodiscard]] virtual EspResult<void> joinAfter(std::uint32_t delayMs) = 0;

    /// Routes the link events of the station to the listener, which must
    /// outlive the seam.
    virtual void subscribe(IWifiLinkListener& listener) = 0;

    /// Dotted IPv4 address of the station; empty when it has none.
    [[nodiscard]] virtual std::string ipAddress() const = 0;
};

}  // namespace boot_shell
