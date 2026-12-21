// uses-cert: stamp-file GOLD 0B6F-C598-97F9-B5D4
/// @file
/// Release of the node a station was pinned to, through ESP-IDF.

#include "boot_shell/idf_station_pin.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// Reads the settings, clears the pin and writes them back.
// uses-cert: stamp GOLD A2A1-58D1-BB7B-99E5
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
