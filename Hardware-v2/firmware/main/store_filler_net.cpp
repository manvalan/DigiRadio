/**
 * @file    store_filler_net.cpp
 * @brief   Network of the store filler: Wi-Fi and one read-only GET.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * The home network saved by the safe image (NVS safe_wifi) is read and never
 * written; the Wi-Fi driver keeps its settings in RAM. The access point is
 * the way in when that network is out of reach. Its name must not contain the
 * safe image's: recovery::isSafeImage() recognises the safe image by it.
 *
 * @author  Michele Bigi
 * @date    2026-12-22
 */

#include "store_filler.hpp"

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include <cstdint>

#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>

namespace store_filler {
namespace {

constexpr char kTag[] = "store_filler";
constexpr char kNvsNs[] = "safe_wifi";
constexpr char kApPassword[] = "digiradio";

std::atomic<bool> gHasAddress{false};

void onEvent(void* /*arg*/, esp_event_base_t base, int32_t id, void* data)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const auto* event = static_cast<ip_event_got_ip_t*>(data);
        gHasAddress.store(true);
        ESP_LOGI(kTag, "http://" IPSTR "/api/store/state",
                 IP2STR(&event->ip_info.ip));
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        gHasAddress.store(false);
        (void)esp_wifi_connect();
    }
}

void joinHomeNetwork()
{
    // No erase on failure, unlike a normal boot: the filler only reads NVS.
    nvs_handle_t nvs = 0;
    if (nvs_flash_init() != ESP_OK
        || nvs_open(kNvsNs, NVS_READONLY, &nvs) != ESP_OK) {
        ESP_LOGW(kTag, "no saved home network: access point only");
        return;
    }
    std::array<char, 33> ssid = {};
    std::array<char, 65> pass = {};
    std::size_t ssidLen = ssid.size();
    std::size_t passLen = pass.size();
    const bool ok = nvs_get_str(nvs, "ssid", ssid.data(), &ssidLen) == ESP_OK
                    && nvs_get_str(nvs, "pass", pass.data(), &passLen)
                           == ESP_OK;
    nvs_close(nvs);
    if (!ok || ssid[0] == '\0') {
        ESP_LOGW(kTag, "no saved home network: access point only");
        return;
    }
    wifi_config_t sta = {};
    std::strncpy(reinterpret_cast<char*>(sta.sta.ssid), ssid.data(),
                 sizeof(sta.sta.ssid) - 1);
    std::strncpy(reinterpret_cast<char*>(sta.sta.password), pass.data(),
                 sizeof(sta.sta.password) - 1);
    // Mesh: take the strongest node, not the first one found.
    sta.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    sta.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    if (esp_wifi_set_config(WIFI_IF_STA, &sta) == ESP_OK) {
        (void)esp_wifi_connect();
    }
}

void startWifi()
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 0;
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    (void)esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &onEvent,
                                     nullptr);
    (void)esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &onEvent,
                                     nullptr);

    std::array<std::uint8_t, 6> mac = {};
    (void)esp_read_mac(mac.data(), ESP_MAC_WIFI_SOFTAP);
    wifi_config_t ap = {};
    std::snprintf(reinterpret_cast<char*>(ap.ap.ssid), sizeof(ap.ap.ssid),
                  "DigiRadio-FILL-%02X%02X", mac[4], mac[5]);
    std::strncpy(reinterpret_cast<char*>(ap.ap.password), kApPassword,
                 sizeof(ap.ap.password) - 1);
    ap.ap.ssid_len = static_cast<std::uint8_t>(
        std::strlen(reinterpret_cast<const char*>(ap.ap.ssid)));
    ap.ap.channel = 1;
    ap.ap.max_connection = 3;
    ap.ap.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
}

[[nodiscard]] const char* token(Phase phase)
{
    switch (phase) {
    case Phase::Waiting:
        return "waiting";
    case Phase::Writing:
        return "writing";
    case Phase::Ready:
        return "ready";
    case Phase::Failed:
        break;
    }
    return "failed";
}

[[nodiscard]] bool pendingVerify()
{
    esp_ota_img_states_t state = ESP_OTA_IMG_UNDEFINED;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state)
               == ESP_OK
           && state == ESP_OTA_IMG_PENDING_VERIFY;
}

/** Answers from the fill task's report: reads no store, writes nothing. */
esp_err_t handleState(httpd_req_t* req)
{
    const Report now = report();
    const auto& [patch, dab, fm] = now.header.entries;
    std::array<char, 384> json = {};
    std::snprintf(
        json.data(), json.size(),
        R"({"state":"%s","result":"%s","pending_verify":%s,"restart_in_s":%lu,)"
        R"("images":{"patch":{"size":%lu,"crc32":"%08lx"},)"
        R"("dab":{"size":%lu,"crc32":"%08lx"},)"
        R"("fm":{"size":%lu,"crc32":"%08lx"}}})",
        token(now.phase), now.result, pendingVerify() ? "true" : "false",
        static_cast<unsigned long>(now.restartInS),
        static_cast<unsigned long>(patch.size),
        static_cast<unsigned long>(patch.crc32),
        static_cast<unsigned long>(dab.size),
        static_cast<unsigned long>(dab.crc32),
        static_cast<unsigned long>(fm.size),
        static_cast<unsigned long>(fm.crc32));
    (void)httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, json.data());
}

void startServer()
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = nullptr;
    if (httpd_start(&server, &cfg) != ESP_OK) {
        ESP_LOGE(kTag, "web server failed");
        return;
    }
    static const httpd_uri_t state = {.uri = "/api/store/state",
                                      .method = HTTP_GET,
                                      .handler = &handleState,
                                      .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &state);
}

} // namespace

bool stationHasAddress()
{
    return gHasAddress.load();
}

void startNetwork()
{
    startWifi();
    joinHomeNetwork();
    startServer();
}

} // namespace store_filler

namespace store_filler {

namespace {
// esp_wifi_set_max_tx_power takes quarter dBm: 8 = 2 dBm (the minimum),
// 80 = 20 dBm (the default ceiling).
constexpr std::int8_t kQuietTxQuarterDbm = 8;
constexpr std::int8_t kNormalTxQuarterDbm = 80;
} // namespace

void quietRadio()
{
    (void)esp_wifi_set_max_tx_power(kQuietTxQuarterDbm);
}

void normalRadio()
{
    (void)esp_wifi_set_max_tx_power(kNormalTxQuarterDbm);
}

} // namespace store_filler
