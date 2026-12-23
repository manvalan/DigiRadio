// uses-cert: stamp-file GOLD BEB1-9D6E-13F1-B566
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

// uses-cert: stamp GOLD 9841-829E-D416-78C5
std::expected<void, setup_ap::ScanError> IdfScanApi::start()
{
    if (const esp_err_t code = listener_.arm(); code != ESP_OK) {
        return std::unexpected(errorOf(code));
    }
    const wifi_scan_config_t everything{};
    if (const esp_err_t code = esp_wifi_scan_start(&everything, false);
        code != ESP_OK) {
        return std::unexpected(errorOf(code));
    }
    return {};
}

// uses-cert: stamp GOLD 65B0-FF5F-83F7-6231
ScanProgress IdfScanApi::progress() const
{
    return listener_.progress();
}

// uses-cert: stamp GOLD D1B5-88AE-62AA-8F56
void IdfScanApi::pause(core::Delay<core::ms> step)
{
    vTaskDelay(pdMS_TO_TICKS(step.value()));
}

// uses-cert: stamp GOLD D13A-0C13-81F9-43D0
void IdfScanApi::stop()
{
    static_cast<void>(esp_wifi_scan_stop());
    static_cast<void>(esp_wifi_clear_ap_list());
}

// uses-cert: stamp GOLD 80CE-9903-7580-A22A
setup_ap::ScanRecords IdfScanApi::records() { return collectScan(); }

}  // namespace setup_ap_shell
