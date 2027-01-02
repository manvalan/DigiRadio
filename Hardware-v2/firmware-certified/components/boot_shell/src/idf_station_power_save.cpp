// uses-cert: stamp-file GOLD 1A3F-21BF-0DE2-E725
/// @file
/// ESP-IDF forwarders of the sleep of the Wi-Fi station.

#include "boot_shell/idf_station_power_save.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/idf_power_save.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD 35C0-4F08-10AC-E24F
std::expected<void, boot::BootError> IdfStationPowerSave::apply(
    boot::StationPowerSave mode)
{
    kept_.store(mode);
    const EspCode code = esp_wifi_set_ps(driverPowerSave(mode));
    if (code == kEspOk || code == ESP_ERR_WIFI_NOT_INIT) {
        return {};
    }
    return std::unexpected(boot::BootError::PowerSaveFailed);
}

// uses-cert: stamp GOLD 3558-DD32-B14C-5DA5
EspResult<void> IdfStationPowerSave::applyKept() const
{
    return statusOf(esp_wifi_set_ps(driverPowerSave(kept_.load())));
}

}  // namespace boot_shell
