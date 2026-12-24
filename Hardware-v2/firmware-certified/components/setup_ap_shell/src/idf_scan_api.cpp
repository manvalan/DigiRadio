// uses-cert: stamp-file GOLD 22C0-88A4-DEFC-66DB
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
// uses-cert: stamp GOLD 615D-1D0F-524F-2D39
api::WifiSecurity securityOf(wifi_auth_mode_t mode)
{
    const auto* found =
        std::ranges::find(kSecurities, mode, &Security::first);
    return found != kSecurities.end() ? found->second
                                      : api::WifiSecurity::Unknown;
}

/// Why ESP-IDF did not scan.
// uses-cert: stamp GOLD 5C89-E58C-C2F8-E518
setup_ap::ScanError errorOf(esp_err_t code)
{
    return code == ESP_ERR_WIFI_STATE ? setup_ap::ScanError::Busy
                                      : setup_ap::ScanError::Radio;
}

/// The name of a record, up to its terminator.
// uses-cert: stamp GOLD 2836-05BB-F49D-A710
std::string nameOf(const wifi_ap_record_t& record)
{
    const auto* end = std::find(std::begin(record.ssid),
                                std::end(record.ssid), '\0');
    return std::string(std::begin(record.ssid), end);
}

/// Appends a record whose channel the API can express.
// uses-cert: stamp GOLD 867C-D003-30F5-2F2F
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
// uses-cert: stamp GOLD 5499-6BCB-54D0-77AA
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

// uses-cert: stamp GOLD 2DD0-F620-3940-61EC
IdfScanApi::IdfScanApi(boot_shell::ScanDoneListener& listener) noexcept
    : listener_(listener)
{
}

// uses-cert: stamp GOLD D24A-909D-42CE-2CA3
std::expected<void, setup_ap::ScanError> IdfScanApi::start()
{
    if (const esp_err_t code = listener_.listen(); code != ESP_OK) {
        return std::unexpected(errorOf(code));
    }
    const wifi_scan_config_t everything{};
    if (const esp_err_t code = esp_wifi_scan_start(&everything, false);
        code != ESP_OK) {
        return std::unexpected(errorOf(code));
    }
    return {};
}

// uses-cert: stamp GOLD 99BC-A8D7-8F7E-B633
void IdfScanApi::pause(core::Delay<core::ms> step)
{
    vTaskDelay(pdMS_TO_TICKS(step.value()));
}

// uses-cert: stamp GOLD E9BA-B5EF-1038-9FFB
void IdfScanApi::stop()
{
    static_cast<void>(esp_wifi_scan_stop());
}

// uses-cert: stamp GOLD 0111-9BEB-2AF4-4067
void IdfScanApi::forget()
{
    static_cast<void>(esp_wifi_clear_ap_list());
}

// uses-cert: stamp GOLD C5A7-E33D-2EBA-32FA
setup_ap::ScanRecords IdfScanApi::records() { return collectScan(); }

}  // namespace setup_ap_shell
