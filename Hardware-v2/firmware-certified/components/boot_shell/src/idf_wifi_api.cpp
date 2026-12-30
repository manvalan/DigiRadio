// uses-cert: stamp-file GOLD B1F4-8708-86A8-F56A
/// @file
/// ESP-IDF forwarders of the Wi-Fi station seam. Each method is a short run
/// of ESP-IDF calls; no event handler is registered.

#include "boot_shell/idf_wifi_api.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "boot/join_failure_constants.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/idf_station_power_save.hpp"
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
// uses-cert: stamp GOLD 2149-9E7C-458E-8A3C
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
// uses-cert: stamp GOLD 3C91-6A2F-8B97-4A1B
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
// uses-cert: stamp GOLD BDBE-C87A-C79F-8C03
EspResult<void> initDriver()
{
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    return statusOf(esp_wifi_init(&init));
}

/// Sets the mode the station needs, starts the radio and asks for the sleep
/// kept: the modem sleep until VBUS is read (R2b in
/// elementi/rete-lenta-scheda1.md). The start is asked again on a running
/// driver, because its state cannot be read. A refused sleep does not stop
/// the station: the radio still works, only slower, and the health reads
/// from the driver the sleep it holds.
// uses-cert: stamp GOLD 5B69-4146-7ED5-9E6D
EspResult<void> startInMode(RadioMode current,
                            const IdfStationPowerSave& sleep)
{
    const bool both =
        stationModeFor(current) == RadioMode::AccessPointAndStation;
    const wifi_mode_t mode = both ? WIFI_MODE_APSTA : WIFI_MODE_STA;
    if (const EspCode code = esp_wifi_set_mode(mode); code != kEspOk) {
        return std::unexpected(code);
    }
    if (const EspCode code = esp_wifi_start(); code != kEspOk) {
        return std::unexpected(code);
    }
    static_cast<void>(sleep.applyKept());  // refusal shown by health wifi.ps
    return {};
}

/// Starts the station, initialising the driver only when nothing else did.
// uses-cert: stamp GOLD 1248-4BC3-44C6-9F92
EspResult<void> startRadio(const IdfStationPowerSave& sleep)
{
    if (const auto held = heldMode()) {
        return startInMode(*held, sleep);
    }
    return initDriver().and_then(
        [&sleep] { return startInMode(RadioMode::None, sleep); });
}

/// Sets how the station looks for a node in a mesh network: every channel,
/// the strongest node, a floor for the signal, and 802.11k, 802.11v and MBO.
/// The last three act only when the sdkconfig enables them in the driver.
// uses-cert: stamp GOLD 50A9-889A-0298-E358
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

// The reason codes of the pure rule are those of this driver.
static_assert(boot::kReasonMicFailure == WIFI_REASON_MIC_FAILURE);
static_assert(boot::kReasonFourWayTimeout ==
              WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT);
static_assert(boot::kReasonNoApFound == WIFI_REASON_NO_AP_FOUND);
static_assert(boot::kReasonAuthFail == WIFI_REASON_AUTH_FAIL);
static_assert(boot::kReasonHandshakeTimeout ==
              WIFI_REASON_HANDSHAKE_TIMEOUT);

}  // namespace

// uses-cert: stamp GOLD 2D15-5F99-D3BD-1B6A
EspResult<void> IdfWifiApi::startStation()
{
    return createStationInterface()
        .and_then([this] { return listen(); })
        .and_then([this] { return startRadio(sleep_); });
}

// uses-cert: stamp GOLD 479B-0CCC-1CB4-19F1
boot::IStationPowerSave& IdfWifiApi::powerSave() noexcept
{
    return sleep_;
}

// uses-cert: stamp GOLD 3819-99C8-DD99-F60D
EspResult<void> IdfWifiApi::listen()
{
    if (listener_ != nullptr) {
        return {};
    }
    return statusOf(esp_event_handler_instance_register(
        WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED,
        &IdfWifiApi::onDisconnected, this, &listener_));
}

/// Runs on the event loop task.
// uses-cert: stamp GOLD FDB8-9FA4-CAB9-3214
void IdfWifiApi::onDisconnected(void* self, esp_event_base_t /*base*/,
                                std::int32_t /*event*/, void* data)
{
    const auto* ended =
        static_cast<const wifi_event_sta_disconnected_t*>(data);
    static_cast<IdfWifiApi*>(self)->failure_.note(ended->reason);
}

// uses-cert: stamp GOLD 468B-C636-2F00-34B9
boot::JoinFailureCause IdfWifiApi::joinFailure() const
{
    return failure_.cause();
}

// uses-cert: stamp GOLD 2B66-9131-37E4-00F9
EspResult<void> IdfWifiApi::setTxPowerQuarterDbm(std::int8_t quarterDbm)
{
    return statusOf(esp_wifi_set_max_tx_power(quarterDbm));
}

// uses-cert: stamp GOLD AECF-6BE3-0BBF-E7B5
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

// uses-cert: stamp GOLD 1263-ACE0-4EF6-2889
EspResult<void> IdfWifiApi::join()
{
    if (const auto freed = clearPinnedNode(); !freed) {
        return std::unexpected(freed.error());
    }
    failure_.clear();
    return statusOf(esp_wifi_connect());
}

// uses-cert: stamp GOLD B1BE-1B99-C99F-5D70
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
