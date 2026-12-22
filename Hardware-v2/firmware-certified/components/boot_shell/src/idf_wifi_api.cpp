// uses-cert: stamp-file GOLD BAC7-95D9-5A01-4528
/// @file
/// ESP-IDF forwarders of the Wi-Fi station seam. Each method is a short run
/// of ESP-IDF calls; no event handler is registered.

#include "boot_shell/idf_wifi_api.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/idf_station_pin.hpp"
#include "boot_shell/station_mode.hpp"
#include "boot_shell/wifi_config_field.hpp"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_wifi.h"

namespace boot_shell {

namespace {

/// Name of the default station interface in ESP-IDF.
constexpr char kStationInterfaceKey[] = "WIFI_STA_DEF";

/// Creates the station netif, once: a second creation aborts in ESP-IDF. The
/// TCP/IP stack and the event loop are already up (NetworkStack).
// uses-cert: stamp GOLD FF1C-05FD-BE09-6E98
EspResult<void> createStationInterface()
{
    if (esp_netif_get_handle_from_ifkey(kStationInterfaceKey) != nullptr) {
        return {};
    }
    if (esp_netif_create_default_wifi_sta() == nullptr) {
        return std::unexpected(kEspFail);
    }
    return {};
}

/// Mode the driver holds; nothing before the driver is initialised in this
/// boot, so a mode saved in flash by an earlier boot is never read.
// uses-cert: stamp GOLD 398E-F09A-B2E4-45C0
std::optional<RadioMode> heldMode()
{
    wifi_mode_t mode = WIFI_MODE_NULL;
    if (esp_wifi_get_mode(&mode) != kEspOk) {
        return std::nullopt;
    }
    if (mode == WIFI_MODE_AP) {
        return RadioMode::AccessPoint;
    }
    if (mode == WIFI_MODE_APSTA) {
        return RadioMode::AccessPointAndStation;
    }
    return RadioMode::None;
}

/// Initialises the Wi-Fi driver with the default settings.
// uses-cert: stamp GOLD F8E3-A52E-DD77-D306
EspResult<void> initDriver()
{
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    return statusOf(esp_wifi_init(&init));
}

/// Sets the mode the station needs and starts the radio. The start is asked
/// again on a running driver, because its state cannot be read.
// uses-cert: stamp GOLD A457-E238-6B4B-74E5
EspResult<void> startInMode(RadioMode current)
{
    const bool both =
        stationModeFor(current) == RadioMode::AccessPointAndStation;
    const wifi_mode_t mode = both ? WIFI_MODE_APSTA : WIFI_MODE_STA;
    if (const EspCode code = esp_wifi_set_mode(mode); code != kEspOk) {
        return std::unexpected(code);
    }
    return statusOf(esp_wifi_start());
}

/// Starts the station, initialising the driver only when nothing else did.
// uses-cert: stamp GOLD E76A-8841-9490-4995
EspResult<void> startRadio()
{
    if (const auto held = heldMode()) {
        return startInMode(*held);
    }
    return initDriver().and_then([] { return startInMode(RadioMode::None); });
}

/// Sets how the station looks for a node in a mesh network: every channel,
/// the strongest node, a floor for the signal, and 802.11k, 802.11v and MBO.
/// The last three act only when the sdkconfig enables them in the driver.
// uses-cert: stamp GOLD AA5F-8B1E-0FB9-DA8E
void applyJoinSettings(wifi_sta_config_t& sta)
{
    const boot::StaJoinSettings& settings = boot::kStaJoinSettings;
    sta.scan_method = settings.scanAllChannels ? WIFI_ALL_CHANNEL_SCAN
                                               : WIFI_FAST_SCAN;
    sta.sort_method = settings.sortBySignal ? WIFI_CONNECT_AP_BY_SIGNAL
                                            : WIFI_CONNECT_AP_BY_SECURITY;
    sta.threshold.rssi =
        static_cast<std::int8_t>(settings.minRssiDbm.value());
    sta.rm_enabled = settings.radioMeasurements ? 1 : 0;
    sta.btm_enabled = settings.transitionManagement ? 1 : 0;
    sta.mbo_enabled = settings.multiBandOperation ? 1 : 0;
}

}  // namespace

// uses-cert: stamp GOLD 18D1-7073-8474-2108
EspResult<void> IdfWifiApi::startStation()
{
    return createStationInterface().and_then([] { return startRadio(); });
}

// uses-cert: stamp GOLD 9B66-35E2-B5C1-5BA0
EspResult<void> IdfWifiApi::setTxPowerQuarterDbm(std::int8_t quarterDbm)
{
    return statusOf(esp_wifi_set_max_tx_power(quarterDbm));
}

// uses-cert: stamp GOLD 91B5-012E-1EC7-97A1
EspResult<void> IdfWifiApi::configure(std::string_view ssid,
                                      std::string_view password)
{
    wifi_config_t config{};
    fillCredentialFields(config.sta.ssid, config.sta.password, ssid,
                         password);
    if (!password.empty()) {
        config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    }
    applyJoinSettings(config.sta);
    return statusOf(esp_wifi_set_config(WIFI_IF_STA, &config));
}

// uses-cert: stamp GOLD C01D-19B2-84D8-7127
EspResult<void> IdfWifiApi::join()
{
    if (const auto freed = clearPinnedNode(); !freed) {
        return std::unexpected(freed.error());
    }
    return statusOf(esp_wifi_connect());
}

// uses-cert: stamp GOLD 7EC1-D24E-CC9F-25C8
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
