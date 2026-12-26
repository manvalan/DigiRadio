// uses-cert: stamp-file GOLD C48A-8DCF-9D85-CF08
/// @file
/// Seam over the ESP-IDF Wi-Fi station calls. Each method forwards one call
/// (or a fixed pair of calls); the decisions live in the classes that use it.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "boot/join_failure.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The Wi-Fi station of the board. Only values of this project cross it.
// uses-cert: stamp GOLD 3248-3831-6A36-6C13
class IEspWifiApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspWifiApi() = default;

    /// Creates the station interface and starts the station mode. The network
    /// stack must be up.
    [[nodiscard]] virtual EspResult<void> startStation() = 0;

    /// Sets the maximum transmit power, in quarter dBm units.
    [[nodiscard]] virtual EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) = 0;

    /// Stores the network name and the passphrase for the next join.
    [[nodiscard]] virtual EspResult<void> configure(
        std::string_view ssid, std::string_view password) = 0;

    /// Why the link ended since the last join was started.
    [[nodiscard]] virtual boot::JoinFailureCause joinFailure() const = 0;

    /// Starts a join with the stored settings, now.
    [[nodiscard]] virtual EspResult<void> join() = 0;

    /// Dotted IPv4 address of the station; empty when it has none.
    [[nodiscard]] virtual std::string ipAddress() const = 0;
};

}  // namespace boot_shell
