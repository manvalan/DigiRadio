// uses-cert: stamp-file GOLD 049A-9238-2B3D-798C
/// @file
/// ESP-IDF forwarders of the roaming seam. Each function is a short run of
/// ESP-IDF calls; no event handler is registered.

#include "boot_shell/idf_roaming_api.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/idf_station_pin.hpp"
#include "esp_wifi.h"

namespace boot_shell {

namespace {

/// Copies the address of a node into the type of the core.
// uses-cert: stamp GOLD B32C-896C-4CF6-C7CE
boot::Bssid addressOf(const std::uint8_t (&raw)[kIdfBssidBytes])
{
    boot::Bssid bssid{};
    std::copy(std::begin(raw), std::end(raw), bssid.begin());
    return bssid;
}

/// The node of the core that describes a record of ESP-IDF.
// uses-cert: stamp GOLD E5BA-7ACE-03F6-E9E9
boot::ApCandidate candidateOf(const wifi_ap_record_t& record)
{
    return boot::ApCandidate{addressOf(record.bssid),
                             core::Level<core::dBm>{record.rssi},
                             record.primary};
}

/// Reads the records of the scan that has just ended and frees the list.
// uses-cert: stamp GOLD D954-EF6B-E6B5-8270
EspResult<std::vector<boot::ApCandidate>> collectScan()
{
    std::uint16_t count = boot::kRoamMaxScanNodes;
    std::vector<wifi_ap_record_t> records(count);
    if (const EspCode code = esp_wifi_scan_get_ap_records(&count,
                                                          records.data());
        code != kEspOk) {
        return std::unexpected(code);
    }
    std::vector<boot::ApCandidate> nodes;
    for (std::uint16_t index = 0; index < count; ++index) {
        nodes.push_back(candidateOf(records[index]));
    }
    return nodes;
}

}  // namespace

// The node the station is joined to, from the record of the join.
// uses-cert: stamp GOLD 7816-F4DA-DD3F-861C
std::optional<boot::LinkInfo> IdfRoamingApi::linkInfo() const
{
    wifi_ap_record_t record{};
    if (esp_wifi_sta_get_ap_info(&record) != kEspOk) {
        return std::nullopt;
    }
    return boot::LinkInfo{core::Level<core::dBm>{record.rssi},
                          addressOf(record.bssid), record.primary};
}

// A blocking scan of every channel for the name of the joined network.
// uses-cert: stamp GOLD 7851-C3ED-317D-5E64
EspResult<std::vector<boot::ApCandidate>> IdfRoamingApi::scanJoinedNetwork()
{
    wifi_ap_record_t joined{};
    if (const EspCode code = esp_wifi_sta_get_ap_info(&joined);
        code != kEspOk) {
        return std::unexpected(code);
    }
    wifi_scan_config_t scan{};
    scan.ssid = joined.ssid;
    if (const EspCode code = esp_wifi_scan_start(&scan, true);
        code != kEspOk) {
        return std::unexpected(code);
    }
    return collectScan();
}

// Pins the station to the node and joins again. The pin stays until it is
// released: by the service when the move fails, by the join of the station
// when the link is lost. The driver does not drop it by itself in this build
// (802.11k/v and MBO are off in the sdkconfig).
// uses-cert: stamp GOLD 3FEC-065E-D7E5-27AE
EspResult<void> IdfRoamingApi::joinNode(const boot::Bssid& bssid)
{
    wifi_config_t config{};
    if (const EspCode code = esp_wifi_get_config(WIFI_IF_STA, &config);
        code != kEspOk) {
        return std::unexpected(code);
    }
    config.sta.bssid_set = true;
    std::copy(bssid.begin(), bssid.end(), config.sta.bssid);
    if (const EspCode code = esp_wifi_set_config(WIFI_IF_STA, &config);
        code != kEspOk) {
        return std::unexpected(code);
    }
    static_cast<void>(esp_wifi_disconnect());
    return statusOf(esp_wifi_connect());
}

// Gives the station back its freedom to join any node.
// uses-cert: stamp GOLD 459C-7AA7-DD8B-7B69
EspResult<void> IdfRoamingApi::releaseNode()
{
    return clearPinnedNode();
}

}  // namespace boot_shell
