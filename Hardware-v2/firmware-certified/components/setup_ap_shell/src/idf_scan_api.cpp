// uses-cert: stamp-file GOLD BA1D-13EF-10E3-D5AB
/// @file
/// ESP-IDF calls of the scan.

#include "setup_ap_shell/idf_scan_api.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "setup_ap_shell/scan_shell_constants.hpp"

namespace setup_ap_shell {

namespace {

using Security = std::pair<wifi_auth_mode_t, api::WifiSecurity>;

/// Protections of ESP-IDF that have a word of their own in the API.
constexpr auto kSecurities = std::to_array<Security>({
    {WIFI_AUTH_OPEN, api::WifiSecurity::Open},
    {WIFI_AUTH_WEP, api::WifiSecurity::Wep},
    {WIFI_AUTH_WPA_PSK, api::WifiSecurity::Wpa},
    {WIFI_AUTH_WPA2_PSK, api::WifiSecurity::Wpa2},
    {WIFI_AUTH_WPA_WPA2_PSK, api::WifiSecurity::WpaWpa2},
    {WIFI_AUTH_WPA2_ENTERPRISE, api::WifiSecurity::Wpa2Enterprise},
    {WIFI_AUTH_WPA3_PSK, api::WifiSecurity::Wpa3},
    {WIFI_AUTH_WPA2_WPA3_PSK, api::WifiSecurity::Wpa2Wpa3},
    {WIFI_AUTH_WAPI_PSK, api::WifiSecurity::Wapi},
});

/// The protection of the API for one of ESP-IDF.
// uses-cert: stamp GOLD 6CD5-B57E-6BC4-F8E9
api::WifiSecurity securityOf(wifi_auth_mode_t mode)
{
    const auto* found =
        std::ranges::find(kSecurities, mode, &Security::first);
    return found != kSecurities.end() ? found->second
                                      : api::WifiSecurity::Unknown;
}

/// Why ESP-IDF did not scan.
// uses-cert: stamp GOLD 3583-0313-7881-E563
setup_ap::ScanError errorOf(esp_err_t code)
{
    return code == ESP_ERR_WIFI_STATE ? setup_ap::ScanError::Busy
                                      : setup_ap::ScanError::Radio;
}

/// The name of a record, up to its terminator.
// uses-cert: stamp GOLD 2250-891C-2735-B3D4
std::string nameOf(const wifi_ap_record_t& record)
{
    const auto* end = std::find(std::begin(record.ssid),
                                std::end(record.ssid), '\0');
    return std::string(std::begin(record.ssid), end);
}

/// Appends a record whose channel the API can express.
// uses-cert: stamp GOLD D0B1-2A79-B908-1695
void append(std::vector<api::WifiNetworkView>& nodes,
            const wifi_ap_record_t& record)
{
    const auto channel = api::WifiChannel::make(record.primary);
    if (channel) {
        nodes.push_back({nameOf(record), core::Level<core::dBm>{record.rssi},
                         securityOf(record.authmode), *channel});
    }
}

/// Reads the records of the scan that has just ended and frees the list.
// uses-cert: stamp GOLD 1659-ECD3-65E9-E00F
setup_ap::ScanRecords collectScan()
{
    std::uint16_t count = kScanMaxRecords;
    std::vector<wifi_ap_record_t> records(count);
    if (const esp_err_t code =
            esp_wifi_scan_get_ap_records(&count, records.data());
        code != ESP_OK) {
        static_cast<void>(esp_wifi_clear_ap_list());
        return std::unexpected(errorOf(code));
    }
    records.erase(records.begin() + count, records.end());
    std::vector<api::WifiNetworkView> nodes;
    for (const wifi_ap_record_t& record : records) {
        append(nodes, record);
    }
    return nodes;
}

}  // namespace

// uses-cert: stamp GOLD 57CB-FC0F-755A-33F4
std::expected<void, setup_ap::ScanError> IdfScanApi::start()
{
    if (const esp_err_t code = listenOnce(); code != ESP_OK) {
        return std::unexpected(errorOf(code));
    }
    progress_ = ScanProgress::Running;
    const wifi_scan_config_t everything{};
    if (const esp_err_t code = esp_wifi_scan_start(&everything, false);
        code != ESP_OK) {
        return std::unexpected(errorOf(code));
    }
    return {};
}

// uses-cert: stamp GOLD 6670-AE39-A0B8-B579
ScanProgress IdfScanApi::progress() const { return progress_; }

// uses-cert: stamp GOLD 7AEC-0284-8034-C5C0
void IdfScanApi::pause(core::Delay<core::ms> step)
{
    vTaskDelay(pdMS_TO_TICKS(step.value()));
}

// uses-cert: stamp GOLD 0E24-3C7D-68CB-1703
void IdfScanApi::stop()
{
    static_cast<void>(esp_wifi_scan_stop());
    static_cast<void>(esp_wifi_clear_ap_list());
}

// uses-cert: stamp GOLD 00C6-D8EA-7123-53B0
setup_ap::ScanRecords IdfScanApi::records() { return collectScan(); }

/// Runs on the event loop task; the status is zero for a whole scan.
// uses-cert: stamp GOLD 0E25-628B-303F-656B
void IdfScanApi::onScanDone(void* self, esp_event_base_t /*base*/,
                            std::int32_t /*event*/, void* data)
{
    const auto* done = static_cast<const wifi_event_sta_scan_done_t*>(data);
    static_cast<IdfScanApi*>(self)->progress_ =
        done->status == 0 ? ScanProgress::Done : ScanProgress::Failed;
}

// uses-cert: stamp GOLD EC87-DA82-8FC0-0AE9
esp_err_t IdfScanApi::listenOnce()
{
    if (listener_ != nullptr) {
        return ESP_OK;
    }
    return esp_event_handler_instance_register(
        WIFI_EVENT, WIFI_EVENT_SCAN_DONE, &IdfScanApi::onScanDone, this,
        &listener_);
}

}  // namespace setup_ap_shell
