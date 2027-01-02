// uses-cert: stamp-file GOLD 231E-F676-0780-B629
/// @file
/// ESP-IDF implementation of the Wi-Fi station seam. Compiled for the target
/// only.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "boot/station_power_save.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/idf_station_power_save.hpp"
#include "esp_event.h"

namespace boot_shell {

/// Drives the ESP-IDF Wi-Fi station. The link is read by the caller, through
/// the address; one event handler keeps why a link ended.
// uses-cert: stamp GOLD AA8E-7106-F55F-68F8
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

    /// Why the link ended since the last join was started.
    [[nodiscard]] boot::JoinFailureCause joinFailure() const override;

    /// Starts a join with the stored settings, now.
    [[nodiscard]] EspResult<void> join() override;

    /// Dotted IPv4 address of the station; empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;

    /// The sleep of the station, asked now and kept for its start.
    [[nodiscard]] boot::IStationPowerSave& powerSave() noexcept;

private:
    /// Registers the handler once.
    [[nodiscard]] EspResult<void> listen();

    static void onDisconnected(void* self, esp_event_base_t base,
                               std::int32_t event, void* data);

    boot::JoinFailureLatch failure_;
    esp_event_handler_instance_t listener_{nullptr};
    IdfStationPowerSave sleep_;
};

}  // namespace boot_shell
