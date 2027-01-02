// uses-cert: stamp-file GOLD 295E-84A0-A2E8-5526
/// @file
/// ESP-IDF forwarders of the sleep of the Wi-Fi station.

#include "boot_shell/idf_station_power_save.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/idf_power_save.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD 5F01-6392-3412-D44B
std::expected<void, boot::BootError> IdfDriverSleep::set(
    boot::StationPowerSave mode)
{
    const EspCode code = esp_wifi_set_ps(driverPowerSave(mode));
    if (code == kEspOk || code == ESP_ERR_WIFI_NOT_INIT) {
        return {};
    }
    return std::unexpected(boot::BootError::PowerSaveFailed);
}

// uses-cert: stamp GOLD 49E7-AA5A-FA70-F8DC
std::expected<void, boot::BootError> IdfStationPowerSave::apply(
    boot::StationPowerSave mode)
{
    return kept_.apply(mode);
}

// uses-cert: stamp GOLD F10F-CFA4-8845-9604
EspResult<void> IdfStationPowerSave::applyKept() const
{
    if (!kept_.applyKept()) {
        return std::unexpected(kEspFail);
    }
    return {};
}

}  // namespace boot_shell
