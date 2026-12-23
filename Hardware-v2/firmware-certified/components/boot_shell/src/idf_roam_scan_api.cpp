// uses-cert: stamp-file GOLD CE01-B67E-6E01-C548
/// @file
/// ESP-IDF calls of the scan of the roaming.

#include "boot_shell/idf_roam_scan_api.hpp"

#include <cstdint>
#include <expected>
#include <vector>

#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/idf_node_address.hpp"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

static_assert(kEspErrWifiState == ESP_ERR_WIFI_STATE);
static_assert(kEspErrTimeout == ESP_ERR_TIMEOUT);

namespace {

/// The node of the core that describes a record of ESP-IDF.
// uses-cert: stamp GOLD E84A-7C84-824D-48A9
boot::ApCandidate candidateOf(const wifi_ap_record_t& record)
{
    return boot::ApCandidate{addressOf(record.bssid),
                             core::Level<core::dBm>{record.rssi},
                             record.primary};
}

}  // namespace

// uses-cert: stamp GOLD 8EA5-419A-254D-32BF
EspResult<void> IdfRoamScanApi::start()
{
    if (const EspCode code = esp_wifi_sta_get_ap_info(&joined_);
        code != kEspOk) {
        return std::unexpected(code);
    }
    if (const EspCode code = listener_.arm(); code != kEspOk) {
        return std::unexpected(code);
    }
    wifi_scan_config_t scan{};
    scan.ssid = joined_.ssid;
    return statusOf(esp_wifi_scan_start(&scan, false));
}

// uses-cert: stamp GOLD DC92-0E7A-C1F0-E3FA
ScanProgress IdfRoamScanApi::progress() const
{
    return listener_.progress();
}

// uses-cert: stamp GOLD 1862-DF3F-98C5-1E17
void IdfRoamScanApi::pause(core::Delay<core::ms> step)
{
    vTaskDelay(pdMS_TO_TICKS(step.value()));
}

// uses-cert: stamp GOLD DC40-6FEA-8400-1685
void IdfRoamScanApi::stop()
{
    static_cast<void>(esp_wifi_scan_stop());
    static_cast<void>(esp_wifi_clear_ap_list());
}

// uses-cert: stamp GOLD 5718-EE78-FD85-9B65
EspResult<std::vector<boot::ApCandidate>> IdfRoamScanApi::records()
{
    std::uint16_t count = boot::kRoamMaxScanNodes;
    std::vector<wifi_ap_record_t> records(count);
    if (const EspCode code = esp_wifi_scan_get_ap_records(&count,
                                                          records.data());
        code != kEspOk) {
        static_cast<void>(esp_wifi_clear_ap_list());
        return std::unexpected(code);
    }
    std::vector<boot::ApCandidate> nodes;
    for (std::uint16_t index = 0; index < count; ++index) {
        nodes.push_back(candidateOf(records[index]));
    }
    return nodes;
}

}  // namespace boot_shell
