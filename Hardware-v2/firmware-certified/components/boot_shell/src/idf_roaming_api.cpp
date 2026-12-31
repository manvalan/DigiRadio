// uses-cert: stamp-file GOLD 98D6-7463-2E00-5749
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
#include "boot_shell/idf_power_save.hpp"
#include "boot_shell/idf_station_pin.hpp"
#include "esp_wifi.h"

namespace boot_shell {

namespace {

/// The sleep the driver holds for the station. When it cannot be read, the
/// default of the driver, modem sleep: the health then never claims an awake
/// station it has not seen.
// uses-cert: stamp GOLD C69A-7327-8CD3-4413
boot::StationPowerSave heldPowerSave()
{
    wifi_ps_type_t type = WIFI_PS_MIN_MODEM;
    if (esp_wifi_get_ps(&type) != kEspOk) {
        return boot::StationPowerSave::MinModem;
    }
    return stationPowerSave(type);
}

}  // namespace

// The node the station is joined to, from the record of the join, and the
// sleep the driver holds.
// uses-cert: stamp GOLD 9025-7189-91DA-02FE
std::optional<boot::LinkInfo> IdfRoamingApi::linkInfo() const
{
    wifi_ap_record_t record{};
    if (esp_wifi_sta_get_ap_info(&record) != kEspOk) {
        return std::nullopt;
    }
    return boot::LinkInfo{core::Level<core::dBm>{record.rssi},
                          addressOf(record.bssid), record.primary,
                          heldPowerSave()};
}

// uses-cert: stamp GOLD F7EB-3F4D-D63D-F76B
IdfRoamingApi::IdfRoamingApi(SharedScan& shared) noexcept
    : scanRadio_(shared.done), scanner_(scanRadio_, shared.turn)
{
}

// A scan of every channel, in turn with the other scans and bounded in time.
// uses-cert: stamp GOLD 6280-CD74-92BF-343A
EspResult<std::vector<boot::ApCandidate>> IdfRoamingApi::scanJoinedNetwork()
{
    return scanner_.scan(boot::kRoamScanTimeLimit);
}

// Pins the station to the node and joins again. The pin stays until it is
// released: by the service when the move fails, by the join of the station
// when the link is lost. The driver does not drop it by itself in this build
// (802.11k/v and MBO are off in the sdkconfig).
// uses-cert: stamp GOLD 3F13-7D14-4A02-88D5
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
// uses-cert: stamp GOLD 5EAE-3F78-3F96-3C26
EspResult<void> IdfRoamingApi::releaseNode()
{
    return clearPinnedNode();
}

}  // namespace boot_shell
