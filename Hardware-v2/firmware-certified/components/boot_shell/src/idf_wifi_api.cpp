// uses-cert: stamp-file GOLD 895A-4B3E-460B-7FC4
/// @file
/// ESP-IDF forwarders of the Wi-Fi station seam. Each method is a short run
/// of ESP-IDF calls; the link events are mapped to the listener here.

#include "boot_shell/idf_wifi_api.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/wifi_link_listener.hpp"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_timer.h"
#include "esp_wifi.h"

namespace boot_shell {

namespace {

/// Name of the default station interface in ESP-IDF.
constexpr char kStationInterfaceKey[] = "WIFI_STA_DEF";

/// Name of the one-shot timer that starts a delayed join.
constexpr char kRetryTimerName[] = "wifi_retry";

/// Copies the text into the fixed field, which keeps its terminator.
template <std::size_t Size>
// uses-cert: stamp GOLD ACA5-A2E4-E6C6-84E4
void copyInto(std::uint8_t (&field)[Size], std::string_view text) noexcept
{
    const std::size_t count = std::min(text.size(), Size - 1);
    std::copy_n(text.begin(), count, field);
    field[count] = 0;
}

/// Starts a join with the settings in ESP-IDF, when the timer fires.
// uses-cert: stamp GOLD E706-5BCC-319E-AD2E
void retryJoin(void* context)
{
    static_cast<void>(context);
    static_cast<void>(esp_wifi_connect());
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

}  // namespace

// uses-cert: stamp GOLD 1943-50ED-AAD9-6C16
EspResult<void> IdfWifiApi::startStation()
{
    return startNetworking().and_then([] { return startRadio(); });
}

// uses-cert: stamp GOLD B60E-0FB3-A17A-D5E9
EspResult<void> IdfWifiApi::setTxPowerQuarterDbm(std::int8_t quarterDbm)
{
    return statusOf(esp_wifi_set_max_tx_power(quarterDbm));
}

// uses-cert: stamp GOLD 8A8F-A9B0-606A-5259
EspResult<void> IdfWifiApi::configure(std::string_view ssid,
                                      std::string_view password)
{
    wifi_config_t config{};
    copyInto(config.sta.ssid, ssid);
    copyInto(config.sta.password, password);
    if (!password.empty()) {
        config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    }
    return statusOf(esp_wifi_set_config(WIFI_IF_STA, &config));
}

// uses-cert: stamp GOLD 751D-F1C4-1610-624D
EspResult<void> IdfWifiApi::join()
{
    return statusOf(esp_wifi_connect());
}

// uses-cert: stamp GOLD F444-DB0E-80C9-C5EF
EspResult<void> IdfWifiApi::joinAfter(std::uint32_t delayMs)
{
    return ensureRetryTimer().and_then(
        [this, delayMs] { return armRetryTimer(delayMs); });
}

// uses-cert: stamp GOLD 9214-4B1C-58C0-F076
void IdfWifiApi::subscribe(IWifiLinkListener& listener)
{
    const bool firstSubscription = listener_ == nullptr;
    listener_ = &listener;
    if (firstSubscription) {
        static_cast<void>(esp_event_handler_instance_register(
            WIFI_EVENT, ESP_EVENT_ANY_ID, onEvent, this, nullptr));
        static_cast<void>(esp_event_handler_instance_register(
            IP_EVENT, IP_EVENT_STA_GOT_IP, onEvent, this, nullptr));
    }
}

// uses-cert: stamp GOLD E5F3-54A5-FC7D-DA7C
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

// uses-cert: stamp GOLD 79DC-1CF3-9959-5A46
EspResult<void> IdfWifiApi::ensureRetryTimer()
{
    if (retry_.handle != nullptr) {
        return {};
    }
    const esp_timer_create_args_t args{
        .callback = retryJoin,
        .arg = nullptr,
        .dispatch_method = ESP_TIMER_TASK,
        .name = kRetryTimerName,
        .skip_unhandled_events = false,
    };
    esp_timer_handle_t timer = nullptr;
    const EspCode code = esp_timer_create(&args, &timer);
    if (code != kEspOk) {
        return std::unexpected(code);
    }
    retry_.handle = timer;
    return {};
}

// uses-cert: stamp GOLD AA78-2DD1-287C-D9A8
EspResult<void> IdfWifiApi::armRetryTimer(std::uint32_t delayMs) const
{
    const auto timer = static_cast<esp_timer_handle_t>(retry_.handle);
    static_cast<void>(esp_timer_stop(timer));
    return statusOf(esp_timer_start_once(
        timer, static_cast<std::uint64_t>(delayMs) * kMicrosPerMilli));
}

// uses-cert: stamp GOLD EE96-4097-2BE9-0775
// uses-cert: ignore[CC-001] the ESP-IDF event handler signature is fixed
void IdfWifiApi::onEvent(void* context, const char* base, std::int32_t id,
                         void* data)
{
    static_cast<void>(data);
    auto* self = static_cast<IdfWifiApi*>(context);
    if (self->listener_ == nullptr) {
        return;
    }
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        self->listener_->onLinkDown();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        self->listener_->onLinkUp();
    }
}

}  // namespace boot_shell
