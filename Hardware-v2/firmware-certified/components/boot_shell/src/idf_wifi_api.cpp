// uses-cert: stamp-file GOLD 3AA1-2AB8-88D7-CBAA
/// @file
/// ESP-IDF forwarders of the Wi-Fi station seam. Each method is a short run
/// of ESP-IDF calls; no event handler is registered.

#include "boot_shell/idf_wifi_api.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/idf_station_pin.hpp"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_wifi.h"

namespace boot_shell {

namespace {

/// Name of the default station interface in ESP-IDF.
constexpr char kStationInterfaceKey[] = "WIFI_STA_DEF";

/// Copies the text into the fixed field, which keeps its terminator.
template <std::size_t Size>
// uses-cert: stamp GOLD ACA5-A2E4-E6C6-84E4
void copyInto(std::uint8_t (&field)[Size], std::string_view text) noexcept
{
    const std::size_t count = std::min(text.size(), Size - 1);
    std::copy_n(text.begin(), count, field);
    field[count] = 0;
}

/// Brings up the network interface, the event loop and the station netif.
// uses-cert: stamp GOLD B11A-2268-2273-838E
EspResult<void> startNetworking()
{
    if (const EspCode code = esp_netif_init(); code != kEspOk) {
        return std::unexpected(code);
    }
    if (const EspCode code = esp_event_loop_create_default();
        code != kEspOk) {
        return std::unexpected(code);
    }
    if (esp_netif_create_default_wifi_sta() == nullptr) {
        return std::unexpected(kEspFail);
    }
    return {};
}

/// Starts the Wi-Fi driver in station mode.
// uses-cert: stamp GOLD F24A-F192-A354-84CC
EspResult<void> startRadio()
{
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    if (const EspCode code = esp_wifi_init(&init); code != kEspOk) {
        return std::unexpected(code);
    }
    if (const EspCode code = esp_wifi_set_mode(WIFI_MODE_STA);
        code != kEspOk) {
        return std::unexpected(code);
    }
    return statusOf(esp_wifi_start());
}

/// Sets how the station looks for a node in a mesh network: every channel,
/// the strongest node, a floor for the signal, and 802.11k, 802.11v and MBO.
/// The last three act only when the sdkconfig enables them in the driver.
// uses-cert: stamp GOLD 3D05-C2C7-D0B2-C165
void applyJoinSettings(wifi_sta_config_t& sta)
{
    const boot::StaJoinSettings& settings = boot::kStaJoinSettings;
    sta.scan_method = settings.scanAllChannels ? WIFI_ALL_CHANNEL_SCAN
                                               : WIFI_FAST_SCAN;
    sta.sort_method = settings.sortBySignal ? WIFI_CONNECT_AP_BY_SIGNAL
                                            : WIFI_CONNECT_AP_BY_SECURITY;
    sta.threshold.rssi = settings.minRssiDbm;
    sta.rm_enabled = settings.radioMeasurements ? 1 : 0;
    sta.btm_enabled = settings.transitionManagement ? 1 : 0;
    sta.mbo_enabled = settings.multiBandOperation ? 1 : 0;
}

}  // namespace

// uses-cert: stamp GOLD C79A-6DB6-7E38-F649
EspResult<void> IdfWifiApi::startStation()
{
    return startNetworking().and_then([] { return startRadio(); });
}

// uses-cert: stamp GOLD 6B1A-CBBE-8531-7FDF
EspResult<void> IdfWifiApi::setTxPowerQuarterDbm(std::int8_t quarterDbm)
{
    return statusOf(esp_wifi_set_max_tx_power(quarterDbm));
}

// uses-cert: stamp GOLD 1D17-2F6C-DD87-501D
EspResult<void> IdfWifiApi::configure(std::string_view ssid,
                                      std::string_view password)
{
    wifi_config_t config{};
    copyInto(config.sta.ssid, ssid);
    copyInto(config.sta.password, password);
    if (!password.empty()) {
        config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    }
    applyJoinSettings(config.sta);
    return statusOf(esp_wifi_set_config(WIFI_IF_STA, &config));
}

// uses-cert: stamp GOLD 94A7-A107-F035-7459
EspResult<void> IdfWifiApi::join()
{
    if (const auto freed = clearPinnedNode(); !freed) {
        return std::unexpected(freed.error());
    }
    return statusOf(esp_wifi_connect());
}

// uses-cert: stamp GOLD 8CEA-1D6A-2AC1-ED25
std::string IdfWifiApi::ipAddress() const
{
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey(
        kStationInterfaceKey);
    esp_netif_ip_info_t info{};
    if (netif == nullptr || esp_netif_get_ip_info(netif, &info) != kEspOk ||
        info.ip.addr == 0) {
        return std::string();
    }
    char text[kIpv4TextBytes] = {};
    static_cast<void>(esp_ip4addr_ntoa(&info.ip, text, sizeof(text)));
    return std::string(text);
}

}  // namespace boot_shell
