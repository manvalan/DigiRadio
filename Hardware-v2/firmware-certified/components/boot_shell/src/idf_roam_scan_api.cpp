// uses-cert: stamp-file GOLD 1D6D-6443-1A42-A805
/// @file
/// ESP-IDF calls of the scan of the roaming.

#include "boot_shell/idf_roam_scan_api.hpp"

#include <algorithm>
#include <cstddef>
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
// uses-cert: stamp GOLD E00E-0EF7-0A45-FEF1
boot::ApCandidate candidateOf(const wifi_ap_record_t& record)
{
    return boot::ApCandidate{addressOf(record.bssid),
                             core::Level<core::dBm>{record.rssi},
                             record.primary};
}

}  // namespace

// uses-cert: stamp GOLD BEDB-3F04-CD48-7176
IdfRoamScanApi::IdfRoamScanApi(ScanDoneListener& listener) noexcept
    : listener_(listener)
{
}

// uses-cert: stamp GOLD E214-09F6-8F51-2221
EspResult<void> IdfRoamScanApi::start()
{
    if (const EspCode code = esp_wifi_sta_get_ap_info(&joined_);
        code != kEspOk) {
        return std::unexpected(code);
    }
    return scanForName();
}

// uses-cert: stamp GOLD 1DE3-0AF8-C92A-F3C4
EspResult<void> IdfRoamScanApi::startNamed(std::string_view ssid)
{
    keepName(ssid);
    return scanForName();
}

// uses-cert: stamp GOLD B5B0-947F-9EB6-A087
void IdfRoamScanApi::keepName(std::string_view ssid) noexcept
{
    joined_ = {};
    const std::size_t length =
        std::min(ssid.size(), sizeof(joined_.ssid) - 1);
    std::copy_n(ssid.begin(), length, joined_.ssid);
}

// uses-cert: stamp GOLD F6D2-BA18-20EE-8559
EspResult<void> IdfRoamScanApi::scanForName()
{
    if (const EspCode code = listener_.listen(); code != kEspOk) {
        return std::unexpected(code);
    }
    wifi_scan_config_t scan{};
    scan.ssid = joined_.ssid;
    return statusOf(esp_wifi_scan_start(&scan, false));
}

// uses-cert: stamp GOLD E899-60F9-232B-A55B
void IdfRoamScanApi::pause(core::Delay<core::ms> step)
{
    vTaskDelay(pdMS_TO_TICKS(step.value()));
}

// uses-cert: stamp GOLD 63BC-32F3-D048-6CD8
void IdfRoamScanApi::stop()
{
    static_cast<void>(esp_wifi_scan_stop());
}

// uses-cert: stamp GOLD 087C-309E-68EA-7433
void IdfRoamScanApi::forget()
{
    static_cast<void>(esp_wifi_clear_ap_list());
}

// uses-cert: stamp GOLD 6428-5258-B93E-812A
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
