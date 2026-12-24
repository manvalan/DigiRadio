// uses-cert: stamp-file GOLD 10E5-9B09-2D1D-F15B
/// @file
/// Release of the node a station was pinned to, through ESP-IDF.

#include "boot_shell/idf_station_pin.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// Reads the settings, clears the pin and writes them back.
// uses-cert: stamp GOLD 90BD-404B-EDC6-E927
EspResult<void> clearPinnedNode()
{
    wifi_config_t config{};
    if (const EspCode code = esp_wifi_get_config(WIFI_IF_STA, &config);
        code != kEspOk) {
        return std::unexpected(code);
    }
    if (!config.sta.bssid_set) {
        return {};
    }
    config.sta.bssid_set = false;
    return statusOf(esp_wifi_set_config(WIFI_IF_STA, &config));
}

}  // namespace boot_shell
