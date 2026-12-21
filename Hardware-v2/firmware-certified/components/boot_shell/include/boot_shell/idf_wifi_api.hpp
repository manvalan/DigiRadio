// uses-cert: stamp-file GOLD E2DD-BA4D-4319-5227
/// @file
/// ESP-IDF implementation of the Wi-Fi station seam. Compiled for the target
/// only.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/wifi_link_listener.hpp"

namespace boot_shell {

/// Drives the ESP-IDF Wi-Fi station. Link events arrive on the ESP-IDF event
/// task and are passed to the subscribed listener.
// uses-cert: stamp GOLD EA1D-7E35-5FFE-BE1E
class IdfWifiApi final : public IEspWifiApi {
public:
    /// Starts the network interface and the station mode.
    [[nodiscard]] EspResult<void> startStation() override;

    /// Sets the maximum transmit power, in quarter dBm units.
    [[nodiscard]] EspResult<void> setTxPowerQuarterDbm(
        std::int8_t quarterDbm) override;

    /// Stores the network name and the passphrase for the next join.
    [[nodiscard]] EspResult<void> configure(
        std::string_view ssid, std::string_view password) override;

    /// Starts a join with the stored settings, now.
    [[nodiscard]] EspResult<void> join() override;

    /// Starts a join with the stored settings after the delay.
    [[nodiscard]] EspResult<void> joinAfter(std::uint32_t delayMs) override;

    /// Routes the link events to the listener.
    void subscribe(IWifiLinkListener& listener) override;

    /// Dotted IPv4 address of the station; empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;

private:
    /// Timer of the delayed join, created on the first delayed join.
    // uses-cert: stamp GOLD F774-ADA0-CED6-4466
    struct RetryTimer {
        /// ESP-IDF timer handle; null until the timer is created.
        void* handle = nullptr;
    };

    [[nodiscard]] EspResult<void> ensureRetryTimer();
    [[nodiscard]] EspResult<void> armRetryTimer(std::uint32_t delayMs) const;

    static void onEvent(void* context, const char* base, std::int32_t id,
                        void* data);

    IWifiLinkListener* listener_ = nullptr;
    RetryTimer retry_;
};

}  // namespace boot_shell
