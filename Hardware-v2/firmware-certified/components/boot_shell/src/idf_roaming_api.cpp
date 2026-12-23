// uses-cert: stamp-file GOLD 192D-6DBF-ECD0-F29D
/// @file
/// ESP-IDF forwarders of the roaming seam. Each function is a short run of
/// ESP-IDF calls; the bounded scan is that of RoamScanner.

#include "boot_shell/idf_roaming_api.hpp"

#include <algorithm>
#include <expected>
#include <optional>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/idf_node_address.hpp"
#include "boot_shell/idf_station_pin.hpp"
#include "esp_wifi.h"

namespace boot_shell {

// The node the station is joined to, from the record of the join.
// uses-cert: stamp GOLD 6676-3001-4CD8-8966
std::optional<boot::LinkInfo> IdfRoamingApi::linkInfo() const
{
    wifi_ap_record_t record{};
    if (esp_wifi_sta_get_ap_info(&record) != kEspOk) {
        return std::nullopt;
    }
    return boot::LinkInfo{core::Level<core::dBm>{record.rssi},
                          addressOf(record.bssid), record.primary};
}

// uses-cert: stamp GOLD A3DE-C358-6221-F278
IdfRoamingApi::IdfRoamingApi(SharedScan& shared) noexcept
    : scanRadio_(shared.done), scanner_(scanRadio_, shared.turn)
{
}

// A scan of every channel, in turn with the other scans and bounded in time.
// uses-cert: stamp GOLD C109-7BA8-DBC3-DDD7
EspResult<std::vector<boot::ApCandidate>> IdfRoamingApi::scanJoinedNetwork()
{
    return scanner_.scan(boot::kRoamScanTimeLimit);
}

// Pins the station to the node and joins again. The pin stays until it is
// released: by the service when the move fails, by the join of the station
// when the link is lost. The driver does not drop it by itself in this build
// (802.11k/v and MBO are off in the sdkconfig).
// uses-cert: stamp GOLD DCB4-8882-4E85-71E0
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
// uses-cert: stamp GOLD D561-AE5A-4A99-4545
EspResult<void> IdfRoamingApi::releaseNode()
{
    return clearPinnedNode();
}

}  // namespace boot_shell
