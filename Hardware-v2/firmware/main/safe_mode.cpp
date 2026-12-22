#include <algorithm>
/**
 * @file    safe_mode.cpp
 * @brief   Bring-up image for a new v2 board: Wi-Fi and OTA, analog side off.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * Only 3V3_DIGITAL parts are touched: ENABLE_ANALOG is driven low, the
 * control SPI and every audio pin are never configured, and the BQ25896 gets
 * its charge current limited over I2C. The rest is an access point
 * (DigiRadio-SAFE-xxxx), a form to join a home network, and POST
 * /api/system/ota with the raw image, the same request the full web UI sends.
 *
 * @author  Michele Bigi
 * @date    2026-12-19
 */

#include "safe_mode.hpp"

#include "board_pins.hpp"
#include "board_v2.hpp"
#include "chip_temp.hpp"
#include "crash_record.hpp"
#include "i2s_journal.hpp"
#include "power_trace.hpp"
#include "i2s_line_test.hpp"
#include "i2s_line_test_bt.hpp"
#include "power_monitor.hpp"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/uart.h"
#include "rom/ets_sys.h"
#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

#include <array>
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>

namespace safe_mode {
namespace {

constexpr char kTag[] = "safe_mode";
constexpr char kNvsNs[] = "safe_wifi";
constexpr char kApPassword[] = "digiradio";
constexpr int kOtaChunk = 4096;

char gApSsid[33] = {};
char gStaIp[16] = "-";
char gLastOta[96] = "-";
bool gAnalogOn = false;
/** The audio SPI pins are not reattached after an analog off: the I2S line
 *  test needs a boot where the analog side was never switched on. */
bool gAnalogEverOn = false;
/** The I2S line test owns the analog side and the audio pins while it runs. */
std::atomic<bool> gI2sRunning{false};

void holdAnalogOff()
{
    const auto pin = static_cast<gpio_num_t>(board::pins::EnableAnalog);
    gpio_set_level(pin, 0);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
    ESP_LOGW(kTag, "ENABLE_ANALOG (GPIO%d) held low: 3V3_AUDIO off",
             board::pins::EnableAnalog);
}

void initNvs()
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES
        || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        (void)nvs_flash_erase();
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "NVS init failed: %s", esp_err_to_name(err));
    }
}

bool loadSta(std::string& ssid, std::string& pass)
{
    nvs_handle_t h = 0;
    if (nvs_open(kNvsNs, NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    std::array<char, 33> s = {};
    std::array<char, 65> p = {};
    size_t sl = s.size();
    size_t pl = p.size();
    const bool ok = nvs_get_str(h, "ssid", s.data(), &sl) == ESP_OK
                    && nvs_get_str(h, "pass", p.data(), &pl) == ESP_OK;
    nvs_close(h);
    if (ok) {
        ssid = s.data();
        pass = p.data();
    }
    return ok && !ssid.empty();
}

void saveSta(const std::string& ssid, const std::string& pass)
{
    nvs_handle_t h = 0;
    if (nvs_open(kNvsNs, NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    (void)nvs_set_str(h, "ssid", ssid.c_str());
    (void)nvs_set_str(h, "pass", pass.c_str());
    (void)nvs_commit(h);
    nvs_close(h);
}

void connectSta(const std::string& ssid, const std::string& pass)
{
    wifi_config_t sta = {};
    std::strncpy(reinterpret_cast<char*>(sta.sta.ssid), ssid.c_str(),
                 sizeof(sta.sta.ssid) - 1);
    std::strncpy(reinterpret_cast<char*>(sta.sta.password), pass.c_str(),
                 sizeof(sta.sta.password) - 1);
    (void)esp_wifi_disconnect();
    if (esp_wifi_set_config(WIFI_IF_STA, &sta) == ESP_OK) {
        ESP_LOGI(kTag, "joining \"%s\"", ssid.c_str());
        (void)esp_wifi_connect();
    }
}

void onWifiEvent(void* /*arg*/, esp_event_base_t base, int32_t id,
                 void* data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        std::strcpy(gStaIp, "-");
        vTaskDelay(pdMS_TO_TICKS(3000));
        (void)esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const auto* ev = static_cast<ip_event_got_ip_t*>(data);
        std::snprintf(gStaIp, sizeof(gStaIp), IPSTR, IP2STR(&ev->ip_info.ip));
        ESP_LOGI(kTag, "home network IP %s — OTA: curl --data-binary "
                       "@image.bin http://%s/api/system/ota",
                 gStaIp, gStaIp);
    }
}

void startWifi()
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    (void)esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                     &onWifiEvent, nullptr);
    (void)esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                     &onWifiEvent, nullptr);

    std::array<std::uint8_t, 6> mac = {};
    (void)esp_read_mac(mac.data(), ESP_MAC_WIFI_SOFTAP);
#if CONFIG_DIGIRADIO_PIN_TEST
    // Not the safe marker: recovery must never take this image for a safe one.
#if CONFIG_DIGIRADIO_I2S_TEST
    std::snprintf(gApSsid, sizeof(gApSsid), "DigiRadio-I2S-%02X%02X",
                  mac[4], mac[5]);
#elif CONFIG_DIGIRADIO_MEM_TEST
    std::snprintf(gApSsid, sizeof(gApSsid), "DigiRadio-MEM-%02X%02X",
                  mac[4], mac[5]);
#else
    std::snprintf(gApSsid, sizeof(gApSsid), "DigiRadio-PIN-%02X%02X",
                  mac[4], mac[5]);
#endif
#else
    std::snprintf(gApSsid, sizeof(gApSsid), "DigiRadio-SAFE-%02X%02X",
                  mac[4], mac[5]);
#endif

    wifi_config_t ap = {};
    std::strncpy(reinterpret_cast<char*>(ap.ap.ssid), gApSsid,
                 sizeof(ap.ap.ssid) - 1);
    ap.ap.ssid_len = static_cast<std::uint8_t>(std::strlen(gApSsid));
    std::strncpy(reinterpret_cast<char*>(ap.ap.password), kApPassword,
                 sizeof(ap.ap.password) - 1);
    ap.ap.channel = 1;
    ap.ap.max_connection = 3;
    ap.ap.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(kTag, "access point %s (password %s), http://192.168.4.1/",
             gApSsid, kApPassword);

    std::string ssid;
    std::string pass;
    if (loadSta(ssid, pass)) {
        connectSta(ssid, pass);
    }
}

std::string urlDecode(const std::string& in)
{
    std::string out;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '+') {
            out += ' ';
        } else if (in[i] == '%' && i + 2 < in.size()) {
            out += static_cast<char>(std::strtol(in.substr(i + 1, 2).c_str(),
                                                 nullptr, 16));
            i += 2;
        } else {
            out += in[i];
        }
    }
    return out;
}

std::string formField(const std::string& body, const char* key)
{
    const std::string k = std::string(key) + "=";
    size_t pos = 0;
    while ((pos = body.find(k, pos)) != std::string::npos) {
        if (pos == 0 || body[pos - 1] == '&') {
            const size_t start = pos + k.size();
            const size_t end = body.find('&', start);
            return urlDecode(body.substr(start, end == std::string::npos
                                                    ? std::string::npos
                                                    : end - start));
        }
        pos += k.size();
    }
    return {};
}

esp_err_t handleRoot(httpd_req_t* req)
{
    const esp_app_desc_t* app = esp_app_get_description();
    const esp_partition_t* running = esp_ota_get_running_partition();
    std::string html =
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width'>"
        "<title>DigiRadio TEST</title></head><body style='font-family:sans-serif'>"
        "<h2>DigiRadio v2 — bring-up firmware</h2><p>Analog side ";
    html += gAnalogOn ? "ON (by hand)" : "OFF";
    html += ". Version ";
    html += app->version;
    html += ", partition ";
    html += running != nullptr ? running->label : "?";
    html += ", home IP ";
    html += gStaIp;
    html += ", last OTA ";
    html += gLastOta;
    html +=
        "</p><h3>Bring-up tests</h3><p>"
        "<a href='/api/suite/run'>Digital only</a> · "
        "<a href='/api/suite/run?analog=1'>Full suite (switches the analog side on)</a> · "
        "<a href='/api/suite/report'>Last report</a> · <a href='/api/log'>Log</a> · "
        "<a href='/api/reboot'>Restart</a></p><p>Single tests: "
        "<a href='/api/i2c/scan'>I2C scan</a> · <a href='/api/spi/check'>SPI IDs</a> · "
        "<a href='/api/analog?on=1'>analog on</a> / <a href='/api/analog?on=0'>off</a> · "
        "<a href='/api/si/test'>Si4684</a> · <a href='/api/dsp/test'>ADAU</a> · "
        "<a href='/api/eep/check'>U14 read</a> · <a href='/api/bt/test'>BT1058</a></p>"
        "<p>ADAU-ESP32 I2S link: <a href='/api/board/esp-i2s'>state</a> · "
        "<a href='/api/board/esp-i2s?off=1'>switch off</a> · <a href='/api/board/esp-i2s?off=0'>switch on</a></p>"
        "<h3>Home Wi-Fi</h3><form method='post' action='/wifi'>"
        "SSID <input name='ssid'> Password <input name='pass' type='password'>"
        " <button>Join</button></form>"
        "<h3>Firmware OTA</h3><input type='file' id='f'> "
        "<button onclick='up()'>Upload</button><p id='m'></p><script>"
        "function up(){var f=document.getElementById('f').files[0];if(!f)return;"
        "var m=document.getElementById('m');m.textContent='Uploading…';"
        "fetch('/api/system/ota',{method:'POST',headers:{'Content-Type':"
        "'application/octet-stream'},body:f}).then(r=>r.text()).then(t=>"
        "m.textContent=t).catch(e=>m.textContent=e);}</script></body></html>";
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, html.c_str(), static_cast<ssize_t>(html.size()));
}

esp_err_t handleWifi(httpd_req_t* req)
{
    const int len = req->content_len;
    if (len <= 0 || len > 256) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad form");
    }
    std::string body(static_cast<size_t>(len), '\0');
    int got = 0;
    while (got < len) {
        const int r = httpd_req_recv(req, body.data() + got, len - got);
        if (r <= 0) {
            return ESP_FAIL;
        }
        got += r;
    }
    const std::string ssid = formField(body, "ssid");
    const std::string pass = formField(body, "pass");
    if (ssid.empty()) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "no ssid");
    }
    saveSta(ssid, pass);
    connectSta(ssid, pass);
    const char msg[] = "Joining. The home IP appears on the serial console "
                       "and on this page in a few seconds.";
    return httpd_resp_send(req, msg, HTTPD_RESP_USE_STRLEN);
}

/**
 * GET /api/i2c/scan — probe every 7-bit address on the 3V3_DIGITAL bus.
 * Expected on v2: 0x36 MAX17048, 0x50 24AA025E64, 0x6B BQ25896.
 */
esp_err_t handleI2cScan(httpd_req_t* req)
{
    std::string json = "{\"found\":[";
    i2c_master_bus_handle_t bus = board_v2::i2cBus();
    bool first = true;
    if (bus != nullptr) {
        for (std::uint16_t addr = 0x08; addr < 0x78; ++addr) {
            int acks = 0;
            for (int t = 0; t < 3; ++t) {
                acks += i2c_master_probe(bus, addr, 50) == ESP_OK ? 1 : 0;
            }
            if (acks >= 2) {
                char item[8];
                std::snprintf(item, sizeof(item), "%s\"0x%02X\"",
                              first ? "" : ",", addr);
                json += item;
                first = false;
            }
        }
    }
    json += "],\"bus\":";
    json += bus != nullptr ? "true" : "false";
    json += "}";
    ESP_LOGI(kTag, "I2C scan: %s", json.c_str());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), static_cast<ssize_t>(json.size()));
}

/**
 * GET /api/i2c/hold?pin=50|51 — drive that I2C pin low for 30 s, so the
 * line can be measured at R7/R8; then restart to give the bus back.
 */
void holdTask(void* arg)
{
    const auto pin = static_cast<gpio_num_t>(reinterpret_cast<intptr_t>(arg));
    gpio_reset_pin(pin);
    gpio_set_level(pin, 0);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
    ESP_LOGW(kTag, "GPIO%d held low for 30 s", static_cast<int>(pin));
    vTaskDelay(pdMS_TO_TICKS(30000));
    holdAnalogOff();
    esp_restart();
}

/**
 * GET /api/pin?gpio=N&level=0|1 — drive one line not yet checked for 20 s
 * with the weakest drive (about 5 mA), then float it again. For checking
 * each ESP32 pad with a meter. Analog side off only.
 */
#if CONFIG_DIGIRADIO_PIN_TEST
// Every GPIO that leaves the module and reaches a net on the v2 board.
// Left out: GPIO19 (ENABLE_ANALOG: use /api/analog), GPIO61 (BOOT strap,
// button), USB D+/D- (pads 40/41, not GPIOs), UART0 58/59 (unwired),
// flash/PSRAM (inside the module).
constexpr std::array<int, 27> kProbePins = {
    1, 2, 3, 7, 10, 11, 12, 13, 14, 15, 16, 17, 20, 21, 22, 37,
    42, 46, 47, 48, 50, 51, 52, 53, 54, 55, 0};
constexpr int kProbeCount = 26;
#else
constexpr std::array<int, 9> kProbePins = {7, 10, 11, 16, 37, 42, 46, 47, 48};
constexpr int kProbeCount = 9;
#endif
bool gPinBusy = false;
int gPinSeconds = 20;

void pinTask(void* arg)
{
    const auto packed = reinterpret_cast<intptr_t>(arg);
    const auto pin = static_cast<gpio_num_t>(packed & 0xFF);
    const int level = static_cast<int>((packed >> 8) & 1);
    gpio_reset_pin(pin);
    gpio_set_pull_mode(pin, GPIO_FLOATING);
    gpio_set_drive_capability(pin, GPIO_DRIVE_CAP_0);
    gpio_set_level(pin, level);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, level);
    ESP_LOGW(kTag, "GPIO%d driven %d for %d s", static_cast<int>(pin), level,
             gPinSeconds);
    vTaskDelay(pdMS_TO_TICKS(gPinSeconds * 1000));
    gpio_set_direction(pin, GPIO_MODE_DISABLE);
    gpio_set_pull_mode(pin, GPIO_FLOATING);
    ESP_LOGW(kTag, "GPIO%d released", static_cast<int>(pin));
    gPinBusy = false;
    vTaskDelete(nullptr);
}

esp_err_t handlePin(httpd_req_t* req)
{
    if (gI2sRunning) {
        return httpd_resp_sendstr(req, "busy: I2S line test running");
    }
    char query[32] = {};
    char value[4] = {};
    int pin = -1;
    int level = 1;
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        if (httpd_query_key_value(query, "gpio", value, sizeof(value)) == ESP_OK) {
            pin = std::atoi(value);
        }
        if (httpd_query_key_value(query, "level", value, sizeof(value)) == ESP_OK) {
            level = value[0] == '0' ? 0 : 1;
        }
    }
    int seconds = 20;
#if CONFIG_DIGIRADIO_PIN_TEST
    if (httpd_query_key_value(query, "sec", value, sizeof(value)) == ESP_OK) {
        seconds = std::clamp(std::atoi(value), 1, 300);
    }
#endif
    const auto last = kProbePins.begin() + kProbeCount;
    if (std::find(kProbePins.begin(), last, pin) == last) {
#if CONFIG_DIGIRADIO_PIN_TEST
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "gpio=1|2|3|7|10-17|20-22|37|42|46-48|50-55");
#else
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "gpio=7|10|11|16|37|42|46|47|48");
#endif
    }
#if !CONFIG_DIGIRADIO_PIN_TEST
    if (gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "analog side must be off");
    }
#endif
    if (gPinBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    gPinBusy = true;
    gPinSeconds = seconds;
    (void)xTaskCreate(pinTask, "pin_probe", 2048,
                      reinterpret_cast<void*>(
                          static_cast<intptr_t>(pin | (level << 8))),
                      5, nullptr);
    const std::string reply =
        "{\"gpio\":" + std::to_string(pin) + ",\"level\":"
        + std::to_string(level) + ",\"driven_sec\":"
        + std::to_string(seconds) + "}";
    return httpd_resp_sendstr(req, reply.c_str());
}

/**
 * GET /api/si/test?flash=0|1 — Si4684 alone (analog on); /api/si/result.
 * GET /api/fs/prepare — LittleFS on U3 with the images; /api/fs/result.
 * Both run in a task; the result pages show "running" until done.
 */
std::string gSiLog = "not run";
std::string gFsLog = "not run";
bool gSiFlash = false;
int gSiCtun = 0;
bool gSiRan = false;
bool gLongBusy = false;

void siTask(void* /*arg*/)
{
    gSiLog = "running\n";
    gSiLog = board_v2::si4684SelfTest(gSiFlash, static_cast<std::uint8_t>(gSiCtun));
    ESP_LOGI(kTag, "Si4684 test:\n%s", gSiLog.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

std::string gFsLast = "none";

void hbTask(void* /*arg*/)
{
    // Heartbeat for 10 minutes after a storage preparation: tells a hang
    // (heartbeat stops) from a board alive but off the network (it goes on).
    for (int i = 0; i < 120; ++i) {
        nvs_handle_t h;
        if (nvs_open("diag", NVS_READWRITE, &h) == ESP_OK) {
            (void)nvs_set_u32(h, "hb", static_cast<std::uint32_t>(pdTICKS_TO_MS(xTaskGetTickCount()) / 1000U));
            (void)nvs_commit(h);
            nvs_close(h);
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
    vTaskDelete(nullptr);
}

void loadFsLast()
{
    nvs_handle_t h;
    if (nvs_open("diag", NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    char step[80] = "none";
    std::size_t len = sizeof(step);
    (void)nvs_get_str(h, "fsstep", step, &len);
    char boot[80] = "none";
    len = sizeof(boot);
    (void)nvs_get_str(h, "bootstep", boot, &len);
    std::uint32_t hb = 0;
    const bool hasHb = nvs_get_u32(h, "hb", &hb) == ESP_OK;
    char t[300];
    std::snprintf(t, sizeof(t),
                  "previous boot: last storage step [%s], last heartbeat %s%lu s after boot\n"
                  "last production boot step: [%s]\n"
                  "this boot: reset reason %d\n",
                  step, hasHb ? "" : "none ", static_cast<unsigned long>(hb), boot,
                  static_cast<int>(esp_reset_reason()));
    gFsLast = t;
    (void)nvs_erase_key(h, "fsstep");
    (void)nvs_erase_key(h, "hb");
    (void)nvs_erase_key(h, "bootstep");
    (void)nvs_commit(h);
    nvs_close(h);
}

void fsTask(void* /*arg*/)
{
    (void)xTaskCreate(hbTask, "fs_hb", 3072, nullptr, 2, nullptr);
    gFsLog = "running\n";
    gFsLog = board_v2::prepareStorage();
    ESP_LOGI(kTag, "storage:\n%s", gFsLog.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

esp_err_t handleSiTest(httpd_req_t* req)
{
    if (!gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "analog side is off");
    }
    if (gSiRan) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "once per restart");
    }
    if (gLongBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    char query[32] = {};
    char value[4] = {};
    gSiFlash = false;
    gSiCtun = 0;
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        gSiFlash = httpd_query_key_value(query, "flash", value, sizeof(value)) == ESP_OK
                   && value[0] == '1';
        if (httpd_query_key_value(query, "ctun", value, sizeof(value)) == ESP_OK) {
            gSiCtun = std::atoi(value) & 0x3F;
        }
    }
    gSiRan = true;
    gLongBusy = true;
    (void)xTaskCreate(siTask, "si_test", 12288, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/si/result");
}

std::string gDspLog = "not run";
bool gDspRan = false;

bool gDspEep = false;

void dspTask(void* /*arg*/)
{
    gDspLog = "running\n";
    gDspLog = gDspEep ? board_v2::eepromProbe() : board_v2::dspSelfTest();
    ESP_LOGI(kTag, "DSP test:\n%s", gDspLog.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

esp_err_t handleDspTest(httpd_req_t* req)
{
    if (!gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "analog side is off");
    }
    if (gDspRan) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "once per restart");
    }
    if (gLongBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    gDspEep = std::strstr(req->uri, "/api/eep/") != nullptr;
    gDspRan = true;
    gLongBusy = true;
    (void)xTaskCreate(dspTask, "dsp_test", 12288, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/dsp/result");
}

esp_err_t handleFsPrepare(httpd_req_t* req)
{
    if (gLongBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    gLongBusy = true;
    // Idle priority: long erases busy-wait inside esp_flash; at priority 0
    // the idle task still runs, so the task watchdog does not reset the board.
    (void)xTaskCreate(fsTask, "fs_prep", 12288, nullptr, tskIDLE_PRIORITY, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/fs/result");
}

esp_err_t handleText(httpd_req_t* req, const std::string& text)
{
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_send(req, text.c_str(), static_cast<ssize_t>(text.size()));
}
esp_err_t handleSiResult(httpd_req_t* req) { return handleText(req, gSiLog); }
esp_err_t handleFsResult(httpd_req_t* req) { return handleText(req, gFsLast + gFsLog); }
esp_err_t handleDspResult(httpd_req_t* req) { return handleText(req, gDspLog); }

void rebootTask(void* arg);

/** Last ~12 KB of the log, served at /api/log. */
__NOINIT_ATTR char gLogRing[12288];
__NOINIT_ATTR size_t gLogHead;
__NOINIT_ATTR bool gLogWrapped;
__NOINIT_ATTR std::uint32_t gLogMagic;
portMUX_TYPE gLogMux = portMUX_INITIALIZER_UNLOCKED;
vprintf_like_t gPrevVprintf = nullptr;

int logHook(const char* fmt, va_list args)
{
    char line[256];
    va_list copy;
    va_copy(copy, args);
    const int n = vsnprintf(line, sizeof(line), fmt, copy);
    va_end(copy);
    if (n > 0) {
        const size_t len = std::min(static_cast<size_t>(n), sizeof(line) - 1);
        portENTER_CRITICAL(&gLogMux);
        for (size_t i = 0; i < len; ++i) {
            gLogRing[gLogHead] = line[i];
            gLogHead = (gLogHead + 1) % sizeof(gLogRing);
            if (gLogHead == 0) {
                gLogWrapped = true;
            }
        }
        portEXIT_CRITICAL(&gLogMux);
    }
    return gPrevVprintf != nullptr ? gPrevVprintf(fmt, args) : n;
}

esp_err_t handleLog(httpd_req_t* req)
{
    std::string out;
    portENTER_CRITICAL(&gLogMux);
    if (gLogWrapped) {
        out.assign(gLogRing + gLogHead, sizeof(gLogRing) - gLogHead);
    }
    out.append(gLogRing, gLogHead);
    portEXIT_CRITICAL(&gLogMux);
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_send(req, out.c_str(), static_cast<ssize_t>(out.size()));
}

esp_err_t handleReboot(httpd_req_t* req)
{
    (void)httpd_resp_sendstr(req, "{\"reboot_sec\":2}");
    (void)xTaskCreate(rebootTask, "reboot", 2048, nullptr, 5, nullptr);
    return ESP_OK;
}

esp_err_t handleI2cHold(httpd_req_t* req)
{
    char query[16] = {};
    char value[4] = {};
    int pin = -1;
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK
        && httpd_query_key_value(query, "pin", value, sizeof(value)) == ESP_OK) {
        pin = std::atoi(value);
    }
    if (pin != board::pins::I2cScl && pin != board::pins::I2cSda && pin != 51) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "pin=50|51");
    }
    (void)xTaskCreate(holdTask, "i2c_hold", 2048,
                      reinterpret_cast<void*>(static_cast<intptr_t>(pin)), 5,
                      nullptr);
    return httpd_resp_sendstr(req, "{\"held_low_sec\":30}");
}

/**
 * GET /api/analog?on=1|0 — switch 3V3_AUDIO by hand, for measuring the
 * rails. On: every audio pin floating, ENABLE_ANALOG high, SMODE low (SPI),
 * Si4684 RSTB held low; ADAU1452 stays in reset through R54. Nothing is
 * booted. Every restart turns it off again.
 */
esp_err_t handleAnalog(httpd_req_t* req)
{
    if (gI2sRunning) {
        return httpd_resp_sendstr(req, "busy: I2S line test running");
    }
    char query[16] = {};
    char value[4] = {};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK
        || httpd_query_key_value(query, "on", value, sizeof(value)) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "on=1|0");
    }
    if (value[0] == '1') {
        if (!board_v2::enableAnalog()) {
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                                       "enable failed");
        }
        const auto rst = static_cast<gpio_num_t>(board::pins::Si4684Rstb);
        gpio_set_level(rst, 0);
        gpio_set_direction(rst, GPIO_MODE_OUTPUT);
        gAnalogOn = true;
        gAnalogEverOn = true;
        ESP_LOGW(kTag, "ANALOG ON by hand: 3V3_AUDIO up, chips held in reset");
    } else {
        board_v2::disableAnalog();
        holdAnalogOff();
        gAnalogOn = false;
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, gAnalogOn ? "{\"analog\":\"on\"}"
                                             : "{\"analog\":\"off\"}");
}

/**
 * GET /api/bt/test[?pair=1] — needs the analog side on. Power cycles the
 * BT1058 (RESET# and SYS_CTRL low 2.5 s, then RESET# high, SYS_CTRL high),
 * records its UART banner, asks AT+VER and AT+ADDR, and with pair=1 sends
 * AT+PAIR=1 (discoverable, LED0 blinks). Writes no stored setting.
 * GET /api/bt/result returns the transcript.
 */
std::string gBtLog = "not run";
std::string gBtRx;  // only what the module sent
bool gBtPair = false;
bool gBtBusy = false;
constexpr uart_port_t kBtUart = UART_NUM_1;

void btRead(int ms)
{
    std::array<char, 256> buf = {};
    const TickType_t end = xTaskGetTickCount() + pdMS_TO_TICKS(ms);
    while (xTaskGetTickCount() < end) {
        const int n = uart_read_bytes(kBtUart, buf.data(), buf.size(),
                                      pdMS_TO_TICKS(100));
        if (n > 0) {
            gBtLog.append(buf.data(), static_cast<size_t>(n));
            gBtRx.append(buf.data(), static_cast<size_t>(n));
        }
    }
}

void btSend(const char* cmd)
{
    gBtLog += "\n>> ";
    gBtLog += cmd;
    gBtLog += "\n";
    (void)uart_write_bytes(kBtUart, cmd, std::strlen(cmd));
    (void)uart_write_bytes(kBtUart, "\r\n", 2);
    btRead(1500);
}

void btRun()
{
    gBtLog = "power cycle\n";
    gBtRx.clear();
    const auto rst = static_cast<gpio_num_t>(board::pins::BtReset);
    const auto sys = static_cast<gpio_num_t>(board::pins::BtSysCtrl);
    gpio_reset_pin(rst);
    gpio_reset_pin(sys);
    gpio_set_direction(rst, GPIO_MODE_OUTPUT);
    gpio_set_direction(sys, GPIO_MODE_OUTPUT);
    gpio_set_level(rst, 0);
    gpio_set_level(sys, 0);
    static bool installed = false;
    if (!installed) {
        uart_config_t cfg = {};
        cfg.baud_rate = 115200;
        cfg.data_bits = UART_DATA_8_BITS;
        cfg.parity = UART_PARITY_DISABLE;
        cfg.stop_bits = UART_STOP_BITS_1;
        cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        cfg.source_clk = UART_SCLK_DEFAULT;
        installed = uart_driver_install(kBtUart, 2048, 0, 0, nullptr, 0) == ESP_OK
                    && uart_param_config(kBtUart, &cfg) == ESP_OK;
    }
    // Every run: disableAnalog() hands these pins back to plain GPIO.
    if (!installed
        || uart_set_pin(kBtUart, board::pins::BtUartTx, board::pins::BtUartRx,
                        UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
        gBtLog += "UART init failed\n";
        return;
    }
    vTaskDelay(pdMS_TO_TICKS(2500));
    uart_flush_input(kBtUart);
    gpio_set_level(rst, 1);
    gpio_set_level(sys, 1);
    gBtLog += "SYS_CTRL high, banner:\n";
    btRead(8000);
    btSend("AT");
    btSend("AT+VER");
    btSend("AT+ADDR");
    btSend("AT+NAME");
    const auto answered = [] {
        return gBtRx.find("OK") != std::string::npos
               || gBtRx.find("+VER") != std::string::npos;
    };
    const auto sweep = [&] {
        for (const int baud : {9600, 19200, 38400, 57600, 115200, 230400,
                               460800, 921600}) {
            (void)uart_set_baudrate(kBtUart, static_cast<uint32_t>(baud));
            gBtLog += "\n-- baud ";
            gBtLog += std::to_string(baud);
            gBtRx.clear();
            btSend("AT");
            btSend("AT+VER");
            if (answered()) {
                return true;
            }
        }
        (void)uart_set_baudrate(kBtUart, 115200);
        return false;
    };
    if (!answered() && !sweep()) {
        gBtLog += "\n== TX/RX swapped in software";
        (void)uart_set_pin(kBtUart, board::pins::BtUartRx,
                           board::pins::BtUartTx, UART_PIN_NO_CHANGE,
                           UART_PIN_NO_CHANGE);
        if (!sweep()) {
            (void)uart_set_pin(kBtUart, board::pins::BtUartTx,
                               board::pins::BtUartRx, UART_PIN_NO_CHANGE,
                               UART_PIN_NO_CHANGE);
        }
    }
    {
        // Line levels at the end: 1 = idle high.
        char lv[64];
        std::snprintf(lv, sizeof(lv), "\nlevels: ESP RX(GPIO%d)=%d",
                      board::pins::BtUartRx,
                      gpio_get_level(static_cast<gpio_num_t>(
                          board::pins::BtUartRx)));
        gBtLog += lv;
    }
    if (gBtPair) {
        btSend("AT+PAIR=1");
    }
    gBtLog += "\ndone\n";
    ESP_LOGI(kTag, "BT test:\n%s", gBtLog.c_str());
}

void btTask(void* /*arg*/)
{
    btRun();
    gBtBusy = false;
    vTaskDelete(nullptr);
}

esp_err_t handleBtTest(httpd_req_t* req)
{
    if (!gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "analog side is off");
    }
    if (gBtBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    char query[16] = {};
    char value[4] = {};
    gBtPair = httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK
              && httpd_query_key_value(query, "pair", value, sizeof(value))
                     == ESP_OK
              && value[0] == '1';
    gBtBusy = true;
    (void)xTaskCreate(btTask, "bt_test", 12288, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/bt/result in ~20 s");
}

esp_err_t handleBtResult(httpd_req_t* req)
{
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_send(req, gBtLog.c_str(),
                           static_cast<ssize_t>(gBtLog.size()));
}

/**
 * GET /api/spi/check — read IDs only, nothing is loaded or written.
 * U3 W25Q128 (3V3_DIGITAL, GPIO52-55): JEDEC ID, expected EF 40 18.
 * With the analog side on, on the shared control SPI (GPIO1-3):
 *  - ADAU1452: SELFBOOT low, reset released, three dummy writes to enter
 *    SPI mode, read PLL_CTRL0 (0xF000, reset value 0x0060), reset again.
 *  - Si4684: reset released with SMODE low, READ_REPLY, STATUS0 should
 *    show CTS (bit 7), reset again.
 * Bit-banged in mode 0 at a few hundred kHz.
 */
std::string gSpiLog;

void pinOut(int pin, int level)
{
    const auto g = static_cast<gpio_num_t>(pin);
    gpio_reset_pin(g);
    gpio_set_level(g, level);
    gpio_set_direction(g, GPIO_MODE_OUTPUT);
    gpio_set_level(g, level);
}

void pinIn(int pin)
{
    const auto g = static_cast<gpio_num_t>(pin);
    gpio_reset_pin(g);
    gpio_set_direction(g, GPIO_MODE_INPUT);
    gpio_set_pull_mode(g, GPIO_FLOATING);
}

void pinFloat(int pin)
{
    const auto g = static_cast<gpio_num_t>(pin);
    gpio_reset_pin(g);
    gpio_set_direction(g, GPIO_MODE_DISABLE);
    gpio_set_pull_mode(g, GPIO_FLOATING);
}

struct BbSpi {
    int sclk;
    int mosi;
    int miso;
    std::uint8_t xfer(std::uint8_t out) const
    {
        std::uint8_t in = 0;
        for (int bit = 7; bit >= 0; --bit) {
            gpio_set_level(static_cast<gpio_num_t>(mosi), (out >> bit) & 1U);
            esp_rom_delay_us(2);
            gpio_set_level(static_cast<gpio_num_t>(sclk), 1);
            in = static_cast<std::uint8_t>(
                (in << 1) | gpio_get_level(static_cast<gpio_num_t>(miso)));
            esp_rom_delay_us(2);
            gpio_set_level(static_cast<gpio_num_t>(sclk), 0);
        }
        return in;
    }
};

void hexAppend(const char* label, const std::uint8_t* d, int n)
{
    char item[8];
    gSpiLog += label;
    for (int i = 0; i < n; ++i) {
        std::snprintf(item, sizeof(item), " %02X", d[i]);
        gSpiLog += item;
    }
    gSpiLog += "\n";
}

void checkExtFlash()
{
    const BbSpi bus{board::pins::ExtFlashSclk, board::pins::ExtFlashMosi,
                    board::pins::ExtFlashMiso};
    pinOut(board::pins::ExtFlashCs, 1);
    pinOut(bus.sclk, 0);
    pinOut(bus.mosi, 0);
    pinIn(bus.miso);
    esp_rom_delay_us(50);
    const auto cs = static_cast<gpio_num_t>(board::pins::ExtFlashCs);
    const auto miso = static_cast<gpio_num_t>(bus.miso);
    {
        // DO while U3 is deselected (high-Z): with the ESP32 pull-down it
        // should read 0, with the pull-up 1. A 1 with the pull-down means
        // something holds the line high.
        gpio_set_pull_mode(miso, GPIO_PULLDOWN_ONLY);
        esp_rom_delay_us(200);
        const int down = gpio_get_level(miso);
        gpio_set_pull_mode(miso, GPIO_PULLUP_ONLY);
        esp_rom_delay_us(200);
        const int up = gpio_get_level(miso);
        gpio_set_pull_mode(miso, GPIO_FLOATING);
        char t[96];
        std::snprintf(t, sizeof(t), "U3 DO with CS high: pull-down %d, pull-up %d (want 0, 1)\n", down, up);
        gSpiLog += t;
    }
    // Recovery, all volatile and harmless: 0xFF on all four lines (leaves
    // QPI and continuous read; DO is driven high by the ESP32 for it, IO2/IO3
    // sit on R9/R10), then 0x66+0x99 software reset, then 0xAB release
    // from deep power-down.
    gpio_set_direction(miso, GPIO_MODE_OUTPUT);
    gpio_set_level(miso, 1);
    gpio_set_level(cs, 0);
    (void)bus.xfer(0xFF);
    (void)bus.xfer(0xFF);
    gpio_set_level(cs, 1);
    gpio_set_direction(miso, GPIO_MODE_INPUT);
    esp_rom_delay_us(10);
    gpio_set_level(cs, 0);
    (void)bus.xfer(0x66);
    gpio_set_level(cs, 1);
    esp_rom_delay_us(10);
    gpio_set_level(cs, 0);
    (void)bus.xfer(0x99);
    gpio_set_level(cs, 1);
    esp_rom_delay_us(100);  // tRST 30 us
    gpio_set_level(cs, 0);
    (void)bus.xfer(0xAB);
    gpio_set_level(cs, 1);
    esp_rom_delay_us(50);
    {
        // Status registers 1-3 (05/35/15): QE, protection, drive strength.
        std::uint8_t sr[3] = {};
        const std::uint8_t ops[3] = {0x05, 0x35, 0x15};
        for (int i = 0; i < 3; ++i) {
            gpio_set_level(cs, 0);
            (void)bus.xfer(ops[i]);
            sr[i] = bus.xfer(0x00);
            gpio_set_level(cs, 1);
            esp_rom_delay_us(5);
        }
        hexAppend("U3 status SR1 SR2 SR3:", sr, 3);
    }
    std::array<std::uint8_t, 3> id = {};
    gpio_set_level(static_cast<gpio_num_t>(board::pins::ExtFlashCs), 0);
    (void)bus.xfer(0x9F);
    for (auto& b : id) {
        b = bus.xfer(0x00);
    }
    gpio_set_level(static_cast<gpio_num_t>(board::pins::ExtFlashCs), 1);
    hexAppend("U3 JEDEC ID (want C8 40 18 or EF 40 18):", id.data(), 3);
    for (const int pin : {board::pins::ExtFlashSclk, board::pins::ExtFlashMosi,
                          board::pins::ExtFlashMiso}) {
        pinFloat(pin);
    }
    pinFloat(board::pins::ExtFlashCs);  // R31 keeps CS high
}

void checkAudioSpi()
{
    const BbSpi bus{board::pins::SpiSclk, board::pins::SpiMosi,
                    board::pins::SpiMiso};
    const auto adauCs = static_cast<gpio_num_t>(board::pins::AdauCs);
    const auto siCs = static_cast<gpio_num_t>(board::pins::Si4684Cs);
    pinOut(board::pins::AdauCs, 1);
    pinOut(board::pins::Si4684Cs, 1);
    pinOut(bus.sclk, 0);
    pinOut(bus.mosi, 0);
    pinIn(bus.miso);

    // ADAU1452 ---------------------------------------------------------
    pinOut(board::pins::AdauSelfBoot, 0);
    pinOut(board::pins::AdauReset, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(static_cast<gpio_num_t>(board::pins::AdauReset), 1);
    vTaskDelay(pdMS_TO_TICKS(50));
    for (int i = 0; i < 3; ++i) {  // enter SPI slave mode
        gpio_set_level(adauCs, 0);
        (void)bus.xfer(0x00);
        (void)bus.xfer(0xF8);
        (void)bus.xfer(0x90);
        (void)bus.xfer(0x00);
        (void)bus.xfer(0x00);
        gpio_set_level(adauCs, 1);
        esp_rom_delay_us(20);
    }
    std::array<std::uint8_t, 2> pll = {};
    gpio_set_level(adauCs, 0);
    (void)bus.xfer(0x01);
    (void)bus.xfer(0xF0);
    (void)bus.xfer(0x00);
    pll[0] = bus.xfer(0x00);
    pll[1] = bus.xfer(0x00);
    gpio_set_level(adauCs, 1);
    hexAppend("ADAU1452 PLL_CTRL0 0xF000 (want 00 60):", pll.data(), 2);
    gpio_set_level(static_cast<gpio_num_t>(board::pins::AdauReset), 0);
    pinFloat(board::pins::AdauReset);      // R54 keeps it in reset
    pinFloat(board::pins::AdauSelfBoot);   // R57 pull-up

    // Si4684 -----------------------------------------------------------
    pinOut(board::pins::Si4684Smode, 0);
    pinOut(board::pins::Si4684Rstb, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(static_cast<gpio_num_t>(board::pins::Si4684Rstb), 1);
    vTaskDelay(pdMS_TO_TICKS(20));
    std::array<std::uint8_t, 4> st = {};
    gpio_set_level(siCs, 0);
    (void)bus.xfer(0x00);  // READ_REPLY
    for (auto& b : st) {
        b = bus.xfer(0x00);
    }
    gpio_set_level(siCs, 1);
    hexAppend("Si4684 READ_REPLY STATUS0-3 (want bit7 of first = CTS):",
              st.data(), 4);
    gpio_set_level(static_cast<gpio_num_t>(board::pins::Si4684Rstb), 0);

    for (const int pin : {board::pins::SpiSclk, board::pins::SpiMosi,
                          board::pins::SpiMiso, board::pins::AdauCs,
                          board::pins::Si4684Cs}) {
        pinFloat(pin);
    }
}

#if CONFIG_DIGIRADIO_MEM_TEST
/**
 * GET /api/mem/u3 — U3 read only, no reset: unlike /api/spi/check it never
 * sends 0xFF, 0x66 or 0x99 and never drives DO. Opcodes: 9F, 90, 4B, 5A,
 * 05/35/15, 03 (first 4 KiB). 0xAB (release from deep power-down, then
 * device ID) only when 9F reads all 1s or all 0s, and 9F again after it.
 * Bit-banged mode 0, about 100 kHz.
 */
void u3Read(const BbSpi& bus, std::initializer_list<std::uint8_t> head,
            std::uint8_t* out, int n)
{
    const auto cs = static_cast<gpio_num_t>(board::pins::ExtFlashCs);
    gpio_set_level(cs, 0);
    for (const std::uint8_t b : head) {
        (void)bus.xfer(b);
    }
    for (int i = 0; i < n; ++i) {
        out[i] = bus.xfer(0x00);
    }
    gpio_set_level(cs, 1);
    esp_rom_delay_us(20);
}

std::string u3ReadOnlyProbe()
{
    gSpiLog.clear();
    const BbSpi bus{board::pins::ExtFlashSclk, board::pins::ExtFlashMosi,
                    board::pins::ExtFlashMiso};
    pinOut(board::pins::ExtFlashCs, 1);
    pinOut(bus.sclk, 0);
    pinOut(bus.mosi, 0);
    pinIn(bus.miso);
    const auto miso = static_cast<gpio_num_t>(bus.miso);
    char t[160];
    {
        gpio_set_pull_mode(miso, GPIO_PULLDOWN_ONLY);
        esp_rom_delay_us(200);
        const int down = gpio_get_level(miso);
        gpio_set_pull_mode(miso, GPIO_PULLUP_ONLY);
        esp_rom_delay_us(200);
        const int up = gpio_get_level(miso);
        gpio_set_pull_mode(miso, GPIO_FLOATING);
        std::snprintf(t, sizeof(t), "U3 DO with CS high: pull-down %d, pull-up %d (want 0, 1)\n", down, up);
        gSpiLog += t;
    }
    std::uint8_t id[3] = {};
    u3Read(bus, {0x9F}, id, 3);
    hexAppend("U3 9F JEDEC ID (want C8 40 18 GD25Q128 or EF 40 18):", id, 3);
    const bool allOnes = id[0] == 0xFF && id[1] == 0xFF && id[2] == 0xFF;
    const bool allZeros = id[0] == 0 && id[1] == 0 && id[2] == 0;
    if (allOnes || allZeros) {
        std::uint8_t dev[1] = {};
        u3Read(bus, {0xAB, 0x00, 0x00, 0x00}, dev, 1);
        hexAppend("U3 AB release from power-down, device ID (want 17):", dev, 1);
        esp_rom_delay_us(50);  // tRES1
        u3Read(bus, {0x9F}, id, 3);
        hexAppend("U3 9F again after AB:", id, 3);
    }
    std::uint8_t md[2] = {};
    u3Read(bus, {0x90, 0x00, 0x00, 0x00}, md, 2);
    hexAppend("U3 90 manufacturer/device (want C8 17 or EF 17):", md, 2);
    std::uint8_t uid[16] = {};
    u3Read(bus, {0x4B, 0x00, 0x00, 0x00, 0x00}, uid, 16);
    hexAppend("U3 4B unique ID:", uid, 16);
    std::uint8_t sfdp[8] = {};
    u3Read(bus, {0x5A, 0x00, 0x00, 0x00, 0x00}, sfdp, 8);
    hexAppend("U3 5A SFDP header (want 53 46 44 50 = \"SFDP\"):", sfdp, 8);
    std::uint8_t sr[3] = {};
    u3Read(bus, {0x05}, &sr[0], 1);
    u3Read(bus, {0x35}, &sr[1], 1);
    u3Read(bus, {0x15}, &sr[2], 1);
    hexAppend("U3 status SR1 SR2 SR3:", sr, 3);
    static std::array<std::uint8_t, 4096> data;
    u3Read(bus, {0x03, 0x00, 0x00, 0x00}, data.data(), static_cast<int>(data.size()));
    hexAppend("U3 03 bytes 0-31:", data.data(), 32);
    const auto ff = std::count(data.begin(), data.end(), std::uint8_t{0xFF});
    const auto zero = std::count(data.begin(), data.end(), std::uint8_t{0x00});
    const bool lfs = std::memcmp(data.data() + 8, "littlefs", 8) == 0;
    std::snprintf(t, sizeof(t), "U3 first 4 KiB: %d bytes FF, %d bytes 00, LittleFS magic at 8: %s\n",
                  static_cast<int>(ff), static_cast<int>(zero), lfs ? "yes" : "no");
    gSpiLog += t;
    for (const int pin : {board::pins::ExtFlashSclk, board::pins::ExtFlashMosi,
                          board::pins::ExtFlashMiso}) {
        pinFloat(pin);
    }
    pinFloat(board::pins::ExtFlashCs);  // R31 keeps CS high
    gSpiLog += "nothing written, no reset sent\n";
    return gSpiLog;
}

esp_err_t handleMemU3(httpd_req_t* req)
{
    const std::string out = u3ReadOnlyProbe();
    ESP_LOGI(kTag, "U3 probe:\n%s", out.c_str());
    return handleText(req, out);
}

std::string gU7Log = "not run";
std::uint16_t gU7ClockKHz = 0;

std::uint32_t gU7HoldSec = 0;

void u7Task(void* /*arg*/)
{
    gU7Log = "running\n";
    gU7Log = gU7HoldSec != 0
                 ? board_v2::u7Hold(gU7HoldSec * 1000U)
                 : board_v2::u7Probe(gU7ClockKHz);
    ESP_LOGI(kTag, "U7 probe:\n%s", gU7Log.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

/**
 * GET /api/mem/u7?khz=N — U7 read only through the Si4684 (analog on).
 * GET /api/mem/u7?hold=S — Si4684 patched and idle for S s, for a meter on
 * U7 pins 1 (NVSSB) and 6 (NVSCLK), both idle high in SPI mode 3.
 */
esp_err_t handleMemU7(httpd_req_t* req)
{
    if (!gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "analog side is off");
    }
    if (gLongBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    char query[32] = {};
    char value[8] = {};
    gU7ClockKHz = 0;
    gU7HoldSec = 0;
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        if (httpd_query_key_value(query, "khz", value, sizeof(value)) == ESP_OK) {
            gU7ClockKHz = static_cast<std::uint16_t>(std::clamp(std::atoi(value), 3000, 40000));
        }
        // hold=S: no flash subcommand, Si4684 patched and idle for S s.
        if (httpd_query_key_value(query, "hold", value, sizeof(value)) == ESP_OK) {
            gU7HoldSec = static_cast<std::uint32_t>(std::clamp(std::atoi(value), 5, 120));
        }
    }
    gLongBusy = true;
    (void)xTaskCreate(u7Task, "u7_probe", 12288, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/mem/u7/result");
}

esp_err_t handleMemU7Result(httpd_req_t* req) { return handleText(req, gU7Log); }

#if CONFIG_DIGIRADIO_I2S_TEST
std::string gI2sLog = "not run";
std::atomic<bool> gI2sRan{false};
i2s_line_test::RunOptions gI2sOptions;
constexpr int kPhoneMinS = 30;
constexpr int kPhoneMaxS = 600;
/** AT+PROFILE takes a 16-bit mask (manual example 20651). */
constexpr int kProfileMax = 65535;

void i2sTask(void* /*arg*/)
{
    gI2sLog = "running (about 2 minutes)\n";
    const auto verdicts = i2s_line_test::run(gI2sOptions);
    gI2sLog = i2s_line_test::report(verdicts);
    ESP_LOGI(kTag, "I2S lines:\n%s", gI2sLog.c_str());
    gI2sRunning = false;
    gLongBusy = false;
    vTaskDelete(nullptr);
}

/**
 * GET /api/i2s/run[?forza_esp_i2s=1][&scansione=radio,esp,dsp|1] — every
 * line; GET /api/i2s/run?telefono=180 — only line 5 with a real phone. Every digital audio line, by itself, in one analog
 * cycle that also ends in 3V3_AUDIO off. Once per boot, and only on a boot
 * where the analog side was never switched on. Writes nothing to U3, U7,
 * U14 or the firmware slots. GET /api/i2s/result returns the report.
 */
esp_err_t handleI2sRun(httpd_req_t* req)
{
    if (gI2sRan) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "once per boot");
    }
    if (gAnalogOn || gAnalogEverOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "analog side already used in this boot");
    }
    if (gLongBusy || gBtBusy || gPinBusy) {
        return httpd_resp_sendstr(req, "busy");
    }
    char query[128] = {};
    const esp_err_t got = httpd_req_get_url_query_str(req, query, sizeof(query));
    if (got == ESP_ERR_HTTPD_RESULT_TRUNC) {
        // A cut query would silently start another run than the one asked.
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "query too long");
    }
    const bool hasQuery = got == ESP_OK;
    auto flag = [&](const char* key) {
        char value[4] = {};
        return hasQuery && httpd_query_key_value(query, key, value, sizeof(value)) == ESP_OK
               && value[0] == '1';
    };
    // forza_esp_i2s=1: lines 1 and 2 even with the board's "I2S ESP32
    // spento" option (only where the OUT1 bridge is known to be fixed).
    // scansione=radio|esp|dsp (one, or several with commas; 1 = all):
    // the sweeps, one at a time if wanted. Without it, the base run only.
    char sweep[24] = {};
    const bool hasSweep = hasQuery
                          && httpd_query_key_value(query, "scansione", sweep, sizeof(sweep)) == ESP_OK;
    auto wants = [&](const char* name) {
        return hasSweep && (std::strcmp(sweep, "1") == 0 || std::strstr(sweep, name) != nullptr);
    };
    // telefono=N: line 5 with a real phone for N seconds (30-600), alone.
    char phone[8] = {};
    int phoneS = 0;
    if (hasQuery && httpd_query_key_value(query, "telefono", phone, sizeof(phone)) == ESP_OK) {
        phoneS = std::clamp(std::atoi(phone), kPhoneMinS, kPhoneMaxS);
    }
    // profilo=N: AT+PROFILE value tried first for the BT1058 source role.
    char prof[8] = {};
    int profileN = 0;
    if (hasQuery && httpd_query_key_value(query, "profilo", prof, sizeof(prof)) == ESP_OK) {
        profileN = std::clamp(std::atoi(prof), 0, kProfileMax);
    }
    // cassa=<MAC>: only line 4, to that Bluetooth speaker.
    // Checked here, before the once-per-boot run is spent: a bad MAC
    // (also URL-encoded ':' as %3A) gets a 400 and nothing starts.
    char speaker[40] = {};
    const esp_err_t sp =
        hasQuery ? httpd_query_key_value(query, "cassa", speaker, sizeof(speaker))
                 : ESP_ERR_NOT_FOUND;
    if (sp != ESP_ERR_NOT_FOUND && (sp != ESP_OK || !i2s_line_test::isSpeakerMac(speaker))) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "cassa: 12 hex digits, ':' allowed, not %3A");
    }
    if (sp != ESP_OK) {
        speaker[0] = '\0';
    }
    // parte=linee: lines 1-3 only; parte=bt: line 1 and the BT1058 only.
    char partArg[8] = {};
    auto part = i2s_line_test::RunPart::All;
    if (hasQuery && httpd_query_key_value(query, "parte", partArg, sizeof(partArg)) == ESP_OK) {
        if (std::strcmp(partArg, "linee") == 0) {
            part = i2s_line_test::RunPart::Lines13;
        } else if (std::strcmp(partArg, "bt") == 0) {
            part = i2s_line_test::RunPart::Bt;
        } else {
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "parte: linee or bt");
        }
    }
    gI2sOptions = {flag("forza_esp_i2s"), wants("radio"), wants("esp"), wants("dsp"), phoneS,
                   profileN, part, speaker};
    gI2sRan = true;
    gI2sRunning = true;
    gLongBusy = true;
    gAnalogEverOn = true;
    (void)xTaskCreate(i2sTask, "i2s_lines", 16384, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/i2s/result in about 2 minutes");
}

esp_err_t handleI2sResult(httpd_req_t* req)
{
    // While running, the BT1058 settings found at the start come first: if
    // the test stops half way they are what to put back by hand.
    if (gI2sRunning.load()) {
        return handleText(req, std::string(i2s_line_test::btSettingsFound()) + "\n" + gI2sLog);
    }
    // Before a run: what a reset left of the last one (journal in NVS).
    return handleText(req, gI2sRan ? gI2sLog : gI2sLog + "\n" + i2s_journal::previousRun());
}

std::string gScanLog = "not run";
bool gScanBt1058 = false;

void scanTask(void* /*arg*/)
{
    gScanLog = "running (about 15 s, 35 s with the BT1058)\n";
    gScanLog = i2s_line_test::scanNearby(gScanBt1058);
    ESP_LOGI(kTag, "BT scan:\n%s", gScanLog.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

/**
 * GET /api/bt/scan[?bt1058=1] — Bluetooth devices nearby, no connection,
 * no pairing: the ESP32's own Classic inquiry (analog side not needed);
 * with bt1058=1 also the BT1058's AT+SCAN (analog side already on).
 * GET /api/bt/scan/result returns the list.
 */
esp_err_t handleBtScan(httpd_req_t* req)
{
    if (gLongBusy || gBtBusy || gI2sRunning) {
        return httpd_resp_sendstr(req, "busy");
    }
    char query[16] = {};
    char value[4] = {};
    gScanBt1058 = httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK
                  && httpd_query_key_value(query, "bt1058", value, sizeof(value)) == ESP_OK
                  && value[0] == '1';
    if (gScanBt1058 && !gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "bt1058=1 needs the analog side on");
    }
    gLongBusy = true;
    (void)xTaskCreate(scanTask, "bt_scan", 8192, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/bt/scan/result");
}

esp_err_t handleBtScanResult(httpd_req_t* req) { return handleText(req, gScanLog); }

void btRestoreTask(void* /*arg*/)
{
    gScanLog = "restoring the BT1058 (about 30 s)\n";
    gScanLog = i2s_line_test::restoreBt1058();
    ESP_LOGI(kTag, "BT1058 restore:\n%s", gScanLog.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

/**
 * GET /api/bt/restore — after an interrupted /api/i2s/run: puts the BT1058
 * name, MODCFG, AUXCFG and I2SCFG back to the values saved in NVS before
 * the test changed them. Analog side on by hand first. Result in
 * /api/bt/scan/result. (/api/i2s/run also does this first by itself.)
 */
esp_err_t handleBtRestore(httpd_req_t* req)
{
    if (gLongBusy || gBtBusy || gI2sRunning) {
        return httpd_resp_sendstr(req, "busy");
    }
    if (!gAnalogOn) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "needs the analog side on");
    }
    gLongBusy = true;
    (void)xTaskCreate(btRestoreTask, "bt_restore", 8192, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/bt/scan/result");
}

/**
 * GET /api/temp — ESP32-S31 die temperature and the BQ25896 thermal
 * regulation flag (REG0E bit 7). Read only, any time, also during a test.
 */
esp_err_t handleTemp(httpd_req_t* req)
{
    const std::string line = chip_temp::snapshot("ora");
    return httpd_resp_sendstr(req, line.c_str());
}

/** BQ25896 now: VBUS, VSYS, VBAT, status and faults (one ADC shot). */
esp_err_t handlePower(httpd_req_t* req)
{
    const std::string line = power_trace::now();
    return httpd_resp_sendstr(req, line.c_str());
}
#endif
#endif

esp_err_t handleSpiCheck(httpd_req_t* req)
{
    gSpiLog.clear();
    checkExtFlash();
    if (gAnalogOn) {
        checkAudioSpi();
    } else {
        gSpiLog += "analog side off: ADAU1452 and Si4684 skipped\n";
    }
    ESP_LOGI(kTag, "SPI check:\n%s", gSpiLog.c_str());
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_send(req, gSpiLog.c_str(),
                           static_cast<ssize_t>(gSpiLog.size()));
}

/**
 * Bring-up suite: GET /api/suite/run?analog=1 runs every non-writing test
 * in one go (the analog side is switched on for it and off at the end),
 * stores the report in NVS and restarts so the next run starts clean.
 * GET /api/suite/report returns the last report, also after a restart.
 * Writes stay separate: /api/u14/write?confirm=U14 (analog on).
 */
std::string gSuite;  // report being built
bool gSuiteRunning = false;
int gPass = 0;
int gFail = 0;

void verdict(const char* name, bool ok, const std::string& detail)
{
    ok ? ++gPass : ++gFail;
    gSuite += ok ? "[PASS] " : "[FAIL] ";
    gSuite += name;
    gSuite += "\n";
    std::size_t start = 0;
    while (start < detail.size()) {
        const std::size_t end = detail.find('\n', start);
        const std::string ln = detail.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (!ln.empty()) {
            gSuite += "    ";
            gSuite += ln;
            gSuite += "\n";
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
}

bool has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }

std::string i2cReadReg(std::uint8_t addr, std::uint8_t reg, std::size_t n, std::uint8_t* out)
{
    i2c_master_bus_handle_t bus = board_v2::i2cBus();
    if (bus == nullptr) return "no bus";
    i2c_device_config_t dc = {};
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = addr;
    dc.scl_speed_hz = 100000;
    i2c_master_dev_handle_t dev = nullptr;
    if (i2c_master_bus_add_device(bus, &dc, &dev) != ESP_OK) return "add failed";
    const esp_err_t e = i2c_master_transmit_receive(dev, &reg, 1, out, n, 100);
    (void)i2c_master_bus_rm_device(dev);
    return e == ESP_OK ? "" : esp_err_to_name(e);
}

void suiteDigital()
{
    char line[200];
    const esp_app_desc_t* app = esp_app_get_description();
    std::array<std::uint8_t, 6> mac = {};
    (void)esp_read_mac(mac.data(), ESP_MAC_WIFI_STA);
    std::snprintf(line, sizeof(line),
                  "DigiRadio v2 bring-up report\nboard MAC %02x:%02x:%02x:%02x:%02x:%02x, firmware %s %s\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], app->version, app->date);
    gSuite = line;
    if (board_v2::espI2sDisabled()) {
        gSuite += "board option: ADAU <-> ESP32 I2S link OFF (SDATA_OUT1 slave, I2S checks skipped)\n";
    }
    gSuite += "\n";
    // I2C devices
    std::string found;
    bool m = false, e = false, c = false;
    if (i2c_master_bus_handle_t bus = board_v2::i2cBus(); bus != nullptr) {
        for (std::uint16_t a = 0x08; a < 0x78; ++a) {
            // A single probe on the S31 sometimes acks an empty address and
            // sometimes misses a real one: vote over three.
            int acks = 0;
            for (int t = 0; t < 3; ++t) {
                acks += i2c_master_probe(bus, a, 50) == ESP_OK ? 1 : 0;
            }
            if (acks >= 2) {
                std::snprintf(line, sizeof(line), " 0x%02X", a);
                found += line;
                m |= a == 0x36; e |= a == 0x50; c |= a == 0x6B;
            }
        }
    }
    verdict("I2C: MAX17048 0x36, EEPROM 0x50, BQ25896 0x6B", m && e && c, "found:" + found);
    {
        // Stress: 20 scans counted per address, then 200 register reads per
        // device. Probe-only misses with clean reads point at the probe call,
        // read errors at the bus itself.
        int hits[128] = {};
        constexpr int kScans = 20;
        if (i2c_master_bus_handle_t bus = board_v2::i2cBus(); bus != nullptr) {
            for (int n = 0; n < kScans; ++n) {
                for (std::uint16_t a = 0x08; a < 0x78; ++a) {
                    hits[a] += i2c_master_probe(bus, a, 50) == ESP_OK ? 1 : 0;
                }
            }
        }
        std::string scans = "probe hits in 20 scans:";
        for (int a = 0x08; a < 0x78; ++a) {
            if (hits[a] != 0) {
                std::snprintf(line, sizeof(line), " 0x%02X=%d", a, hits[a]);
                scans += line;
            }
        }
        int errG = 0, errC = 0, errE = 0;
        for (int n = 0; n < 200; ++n) {
            std::uint8_t b[2] = {};
            errG += i2cReadReg(0x36, 0x08, 2, b).empty() ? 0 : 1;
            errC += i2cReadReg(0x6B, 0x14, 1, b).empty() ? 0 : 1;
            errE += i2cReadReg(0x50, 0xFA, 1, b).empty() ? 0 : 1;
        }
        std::snprintf(line, sizeof(line), "\nread errors in 200 reads: MAX17048 %d, BQ25896 %d, EEPROM %d",
                      errG, errC, errE);
        scans += line;
        const bool clean = hits[0x36] == kScans && hits[0x50] == kScans && hits[0x6B] == kScans
                           && errG + errC + errE == 0;
        verdict("I2C stability (20 scans, 600 reads)", clean, scans);
    }
    // EUI-64 (24AA025E64: 0xF8-0xFF, read only)
    std::uint8_t eui[8] = {};
    std::string err = i2cReadReg(0x50, 0xF8, 8, eui);
    std::snprintf(line, sizeof(line), "EUI-64 %02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x %s", eui[0], eui[1],
                  eui[2], eui[3], eui[4], eui[5], eui[6], eui[7], err.c_str());
    verdict("24AA025E64 EUI-64 readable", err.empty() && eui[0] != 0xFF, line);
    // Fuel gauge
    std::uint8_t v[2] = {}, soc[2] = {}, ver[2] = {};
    err = i2cReadReg(0x36, 0x02, 2, v);
    (void)i2cReadReg(0x36, 0x04, 2, soc);
    (void)i2cReadReg(0x36, 0x08, 2, ver);
    const double vcell = ((v[0] << 8) | v[1]) * 78.125e-6;
    std::snprintf(line, sizeof(line), "VCELL %.3f V, SOC %u.%02u %%, VERSION 0x%02x%02x %s", vcell, soc[0],
                  soc[1] * 100 / 256, ver[0], ver[1], err.c_str());
    // Without a cell the BQ25896 holds BAT near its 4.1-4.2 V target and the
    // gauge reports a charge above 100 %: that is not a battery reading.
    const bool noCell = soc[0] > 101;
    verdict(noCell ? "MAX17048 battery reading: NO BATTERY? (charge > 100 %, BAT is the charger's own voltage)"
                   : "MAX17048 battery reading (2.5-4.4 V)",
            err.empty() && vcell > 2.5 && vcell < 4.4 && !noCell, line);
    // Charger
    std::uint8_t st[2] = {}, id[1] = {}, vb[1] = {};
    err = i2cReadReg(0x6B, 0x0B, 2, st);
    (void)i2cReadReg(0x6B, 0x0C, 1, &st[1]);  // second read: current faults, not latched ones
    (void)i2cReadReg(0x6B, 0x14, 1, id);
    (void)i2cReadReg(0x6B, 0x11, 1, vb);
    static const char* kChg[] = {"not charging", "pre-charge", "fast charging", "charge done"};
    std::snprintf(line, sizeof(line), "REG0B 0x%02x (%s, VBUS_STAT %u, PG %u), REG0C fault 0x%02x, "
                  "REG14 0x%02x (PN %u), VBUS %u mV %s",
                  st[0], kChg[(st[0] >> 3) & 3], st[0] >> 5, (st[0] >> 2) & 1, st[1], id[0], (id[0] >> 3) & 7,
                  2600 + (vb[0] & 0x7F) * 100, err.c_str());
    verdict("BQ25896 status, no fault, part number 0", err.empty() && st[1] == 0 && ((id[0] >> 3) & 7) == 0, line);
    {
        std::uint8_t r04[1] = {}, r07[1] = {};
        const std::string e4 = i2cReadReg(0x6B, 0x04, 1, r04);
        const std::string e7 = i2cReadReg(0x6B, 0x07, 1, r07);
        const unsigned ichg = (r04[0] & 0x7FU) * 64U;
        const unsigned wd = (r07[0] >> 4) & 3U;
        std::snprintf(line, sizeof(line), "REG04 0x%02x = charge %u mA, REG07 0x%02x = watchdog %s %s%s",
                      r04[0], ichg, r07[0], wd == 0 ? "off" : wd == 1 ? "40 s" : wd == 2 ? "80 s" : "160 s",
                      e4.c_str(), e7.c_str());
        verdict("BQ25896 settings held (watchdog off, charge current limited)",
                e4.empty() && e7.empty() && wd == 0 && ichg <= static_cast<unsigned>(CONFIG_DIGIRADIO_CHARGE_CURRENT_MA), line);
    }
    // PWR_ALERT
    gpio_reset_pin(static_cast<gpio_num_t>(board::pins::PowerAlert));
    gpio_set_direction(static_cast<gpio_num_t>(board::pins::PowerAlert), GPIO_MODE_INPUT);
    const int alert = gpio_get_level(static_cast<gpio_num_t>(board::pins::PowerAlert));
    verdict("PWR_ALERT (GPIO7) idle high", alert == 1, alert ? "high" : "LOW: an alert is active");
    // U3
    gSpiLog.clear();
    checkExtFlash();
    const std::string idRead = gSpiLog.substr(gSpiLog.find("):", gSpiLog.find("JEDEC")) + 2);  // after the label
    verdict("U3 SPI flash JEDEC (C8 40 18 GD25Q128 or EF 40 18 W25Q128)",
            has(idRead, "C8 40 18") || has(idRead, "EF 40 18"), gSpiLog);
}

// Each analog stage runs on a fresh restart, as the single tests did; a
// stage that resets the board is recorded as a crash and the suite goes on.
constexpr int kLastStage = 4;
const char* const kStageName[] = {"digital", "SPI + Si4684", "ADAU1452 + I2S", "U14 read", "BT1058"};

bool analogUp()
{
    if (!board_v2::enableAnalog()) {
        verdict("analog side on", false, "enableAnalog failed");
        return false;
    }
    gAnalogOn = true;
    gAnalogEverOn = true;
    vTaskDelay(pdMS_TO_TICKS(200));
    return true;
}

void analogDown()
{
    board_v2::disableAnalog();
    holdAnalogOff();
    gAnalogOn = false;
}

void stageSi()
{
    gSpiLog.clear();
    checkAudioSpi();
    verdict("ADAU1452 SPI reset value (PLL_CTRL0 00 60)", has(gSpiLog, "(want 00 60): 00 60"), gSpiLog);
    const std::string dab = board_v2::si4684SelfTest(false, 0);
    verdict("Si4684 DAB boot (HOST_LOAD)", has(dab, "boot (DAB) ok"), dab);
    verdict("Si4684 INTB on GPIO16", has(dab, "-> OK"), "see above");
    const std::string fm = board_v2::si4684FmTest();
    verdict("Si4684 FM boot (HOST_LOAD)", has(fm, "boot (FM) ok"), fm);
}

void stageDsp()
{
    const std::string dsp = board_v2::dspSelfTest();
    verdict("ADAU1452 v5 program over SPI, core running, PLL locked",
            has(dsp, "SPI download ok") && has(dsp, "PLL_LOCK 0x0001"), dsp);
    bool toneOk = false;
    if (const auto at = dsp.find("tone    VU dB:"); at != std::string::npos) {
        float vu[10] = {};
        if (std::sscanf(dsp.c_str() + at + 14, "%f %f %f %f %f %f %f %f %f %f", &vu[0], &vu[1], &vu[2],
                        &vu[3], &vu[4], &vu[5], &vu[6], &vu[7], &vu[8], &vu[9]) == 10) {
            toneOk = vu[8] > -40.0F && vu[9] > -40.0F;
        }
    }
    verdict("ADAU1452 test tone on the output meters", toneOk, "see above");
    long bclk = 0, lrclk = 0;
    if (const auto at = dsp.find("clocks: GPIO46 "); at != std::string::npos) {
        (void)std::sscanf(dsp.c_str() + at, "clocks: GPIO46 %ld Hz, GPIO47 %ld Hz", &bclk, &lrclk);
    }
    char line[120];
    std::snprintf(line, sizeof(line), "BCLK %ld Hz (want 3072000), LRCLK %ld Hz (want 48000)", bclk, lrclk);
    if (board_v2::espI2sDisabled()) {
        gSuite += "[SKIP] I2S ADAU -> ESP32: link off on this board\n    ";
        gSuite += line;
        gSuite += " (both near 0 = OUT1 pins quiet)\n";
        return;
    }
    const bool clocksOk = std::labs(bclk - 3072000) < 20000 && std::labs(lrclk - 48000) < 1000;
    verdict("I2S clocks ADAU -> ESP32", clocksOk, line);
    verdict("I2S data ADAU -> ESP32 (tone captured)",
            clocksOk && has(dsp, "tone    ESP32 tap") && !has(dsp, "no data"),
            "valid only when the clocks pass");
}

void stageEep()
{
    const std::string eep = board_v2::eepromProbe();
    verdict("U14 25AA1024 signature 0x29 (read only)", has(eep, "signature 0x29"), eep);
}

void stageBt()
{
    btRun();
    verdict("BT1058 UART answers (AT, +VER)", has(gBtRx, "+VER"), gBtRx);
}

void putU8(const char* key, std::uint8_t v)
{
    nvs_handle_t h = 0;
    if (nvs_open("suite", NVS_READWRITE, &h) == ESP_OK) {
        (void)nvs_set_u8(h, key, v);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

std::uint8_t getU8(const char* key)
{
    nvs_handle_t h = 0;
    std::uint8_t v = 0;
    if (nvs_open("suite", NVS_READONLY, &h) == ESP_OK) {
        (void)nvs_get_u8(h, key, &v);
        nvs_close(h);
    }
    return v;
}

void saveReport()
{
    nvs_handle_t h = 0;
    if (nvs_open("suite", NVS_READWRITE, &h) == ESP_OK) {
        (void)nvs_set_blob(h, "report", gSuite.data(), gSuite.size());
        (void)nvs_set_i32(h, "pass", gPass);
        (void)nvs_set_i32(h, "fail", gFail);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

std::string loadReport()
{
    nvs_handle_t h = 0;
    std::string out = "no report yet: GET /api/suite/run?analog=1\n";
    if (nvs_open("suite", NVS_READONLY, &h) == ESP_OK) {
        std::size_t n = 0;
        if (nvs_get_blob(h, "report", nullptr, &n) == ESP_OK && n > 0) {
            out.assign(n, '\0');
            (void)nvs_get_blob(h, "report", out.data(), &n);
        }
        std::int32_t p = 0, f = 0;
        (void)nvs_get_i32(h, "pass", &p);
        (void)nvs_get_i32(h, "fail", &f);
        gPass = p;
        gFail = f;
        nvs_close(h);
    }
    return out;
}

bool gSuiteAnalog = false;
int gStage = 0;

void suiteTask(void* /*arg*/)
{
    const int stage = gStage;
    putU8("inprog", static_cast<std::uint8_t>(stage + 1));  // a reset now means a crash in this stage
    ESP_LOGI(kTag, "suite stage %d (%s)", stage, kStageName[stage]);
    if (stage == 0) {
        gPass = gFail = 0;
        suiteDigital();
    } else {
        gSuite += "\n-- stage: ";
        gSuite += kStageName[stage];
        gSuite += " (fresh restart)\n";
        if (analogUp()) {
            if (stage == 1) stageSi();
            if (stage == 2) stageDsp();
            if (stage == 3) stageEep();
            if (stage == 4) stageBt();
            analogDown();
        }
    }
    const bool last = !gSuiteAnalog || stage >= kLastStage;
    if (last) {
        char line[96];
        if (!gSuiteAnalog) gSuite += "\n(analog tests skipped: add analog=1)\n";
        std::snprintf(line, sizeof(line), "\nTOTAL: %d pass, %d fail. Analog side off.\n", gPass, gFail);
        gSuite += line;
        putU8("next", 0);
    } else {
        putU8("next", static_cast<std::uint8_t>(stage + 2));  // stage+1, stored +1
    }
    saveReport();
    putU8("inprog", 0);
    ESP_LOGI(kTag, "suite stage %d done", stage);
    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();
}

void startStage(int stage)
{
    gStage = stage;
    gSuiteRunning = true;
    gSiRan = gDspRan = true;
    (void)xTaskCreate(suiteTask, "suite", 16384, nullptr, 4, nullptr);
}

/** Called once after the server is up: continue a suite left half way. */
void suiteResume()
{
    const int next = getU8("next");     // stage + 1, 0 = nothing pending
    const int inprog = getU8("inprog"); // stage + 1 that was running
    if (next == 0 && inprog == 0) {
        return;
    }
    gSuite = loadReport();
    gSuiteAnalog = getU8("analog") != 0;
    int stage = next - 1;
    if (inprog != 0) {
        char line[120];
        std::snprintf(line, sizeof(line), "stage \"%s\" reset the board (reset reason %d)",
                      kStageName[inprog - 1], static_cast<int>(esp_reset_reason()));
        verdict("stage finished without a reset", false, line);
        stage = inprog;  // skip to the one after
        putU8("inprog", 0);
        if (stage > kLastStage || !gSuiteAnalog) {
            char t[96];
            std::snprintf(t, sizeof(t), "\nTOTAL: %d pass, %d fail. Analog side off.\n", gPass, gFail);
            gSuite += t;
            putU8("next", 0);
            saveReport();
            return;
        }
        saveReport();
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
    startStage(stage);
}

esp_err_t handleSuiteRun(httpd_req_t* req)
{
    if (gSuiteRunning || gLongBusy || gSiRan || gDspRan) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "busy or not fresh: /api/reboot first");
    }
    char query[24] = {};
    char value[4] = {};
    gSuiteAnalog = httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK
                   && httpd_query_key_value(query, "analog", value, sizeof(value)) == ESP_OK
                   && value[0] == '1';
    putU8("next", 0);
    putU8("inprog", 0);
    putU8("analog", gSuiteAnalog ? 1 : 0);
    startStage(0);
    return httpd_resp_sendstr(req, "started; the board restarts between stages (about 2 minutes), "
                                   "then read /api/suite/report");
}

esp_err_t handleSuiteReport(httpd_req_t* req)
{
    const bool pending = gSuiteRunning || getU8("next") != 0;
    const std::string r = pending ? std::string("running...\n") + (gSuiteRunning ? gSuite : loadReport())
                                  : loadReport();
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_send(req, r.c_str(), static_cast<ssize_t>(r.size()));
}

/** GET /api/board/esp-i2s?off=1|0 — per-board switch of the ADAU <-> ESP32 I2S link. */
esp_err_t handleEspI2s(httpd_req_t* req)
{
    char query[16] = {};
    char value[4] = {};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK
        && httpd_query_key_value(query, "off", value, sizeof(value)) == ESP_OK) {
        if (!board_v2::setEspI2sDisabled(value[0] == '1')) {
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "NVS write failed");
        }
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, board_v2::espI2sDisabled() ? "{\"esp_i2s\":\"off\"}"
                                                              : "{\"esp_i2s\":\"on\"}");
}

std::string gU14Log = "not run";
void u14Task(void* /*arg*/)
{
    gU14Log = "writing, keep the power on\n";
    gU14Log = board_v2::eepromWrite();
    ESP_LOGI(kTag, "U14: %s", gU14Log.c_str());
    gLongBusy = false;
    vTaskDelete(nullptr);
}

esp_err_t handleU14Write(httpd_req_t* req)
{
    char query[24] = {};
    char value[8] = {};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK
        || httpd_query_key_value(query, "confirm", value, sizeof(value)) != ESP_OK
        || std::strcmp(value, "U14") != 0) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "needs confirm=U14");
    }
    if (!gAnalogOn || gLongBusy || gDspRan) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "analog on and a fresh restart needed");
    }
    gDspRan = true;
    gLongBusy = true;
    (void)xTaskCreate(u14Task, "u14", 12288, nullptr, 4, nullptr);
    return httpd_resp_sendstr(req, "started, read /api/u14/result");
}
esp_err_t handleU14Result(httpd_req_t* req) { return handleText(req, gU14Log); }


void rebootTask(void* /*arg*/)
{
    vTaskDelay(pdMS_TO_TICKS(2000));
    holdAnalogOff();
    esp_restart();
}

esp_err_t handleOta(httpd_req_t* req)
{
#if CONFIG_DIGIRADIO_PIN_TEST
    // The other slot holds the safe image: this test image never writes it.
    return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN,
                               "{\"error\":\"pin test image: no OTA\"}");
#endif
    const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
    if (target == nullptr || req->content_len <= 0
        || static_cast<size_t>(req->content_len) > target->size) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "{\"error\":\"size\"}");
    }
    esp_ota_handle_t ota = 0;
    if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &ota) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                                   "{\"error\":\"begin\"}");
    }
    ESP_LOGI(kTag, "OTA: %d bytes to %s", req->content_len, target->label);
    static std::array<char, kOtaChunk> buf;
    int left = req->content_len;
    while (left > 0) {
        const int r = httpd_req_recv(req, buf.data(),
                                     left < kOtaChunk ? left : kOtaChunk);
        if (r == HTTPD_SOCK_ERR_TIMEOUT) {
            continue;
        }
        if (r <= 0 || esp_ota_write(ota, buf.data(), static_cast<size_t>(r))
                          != ESP_OK) {
            esp_ota_abort(ota);
            std::snprintf(gLastOta, sizeof(gLastOta), "failed while writing");
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                                       "{\"error\":\"write\"}");
        }
        left -= r;
    }
    const esp_err_t end = esp_ota_end(ota);
    if (end != ESP_OK || esp_ota_set_boot_partition(target) != ESP_OK) {
        std::snprintf(gLastOta, sizeof(gLastOta), "image rejected: %s",
                      esp_err_to_name(end));
        ESP_LOGE(kTag, "OTA image rejected: %s", esp_err_to_name(end));
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
                                   "{\"error\":\"image\"}");
    }
    ESP_LOGI(kTag, "OTA stored in %s, rebooting", target->label);
    httpd_resp_set_type(req, "application/json");
    (void)httpd_resp_sendstr(req, "{\"status\":\"stored\",\"reboot_sec\":2}");
    (void)xTaskCreate(rebootTask, "ota_reboot", 2048, nullptr, 5, nullptr);
    return ESP_OK;
}

void startServer()
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 8192;
    cfg.recv_wait_timeout = 30;
    cfg.max_uri_handlers = 32;
    httpd_handle_t server = nullptr;
    if (httpd_start(&server, &cfg) != ESP_OK) {
        ESP_LOGE(kTag, "web server failed");
        return;
    }
    static const httpd_uri_t root = {.uri = "/", .method = HTTP_GET,
                                     .handler = &handleRoot,
                                     .user_ctx = nullptr};
    static const httpd_uri_t wifi = {.uri = "/wifi", .method = HTTP_POST,
                                     .handler = &handleWifi,
                                     .user_ctx = nullptr};
    static const httpd_uri_t ota = {.uri = "/api/system/ota",
                                    .method = HTTP_POST,
                                    .handler = &handleOta,
                                    .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &root);
    (void)httpd_register_uri_handler(server, &wifi);
    (void)httpd_register_uri_handler(server, &ota);
    static const httpd_uri_t scan = {.uri = "/api/i2c/scan",
                                     .method = HTTP_GET,
                                     .handler = &handleI2cScan,
                                     .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &scan);
    static const httpd_uri_t hold = {.uri = "/api/i2c/hold",
                                     .method = HTTP_GET,
                                     .handler = &handleI2cHold,
                                     .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &hold);
    static const httpd_uri_t analog = {.uri = "/api/analog",
                                       .method = HTTP_GET,
                                       .handler = &handleAnalog,
                                       .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &analog);
    static const httpd_uri_t btTest = {.uri = "/api/bt/test",
                                       .method = HTTP_GET,
                                       .handler = &handleBtTest,
                                       .user_ctx = nullptr};
    static const httpd_uri_t btResult = {.uri = "/api/bt/result",
                                         .method = HTTP_GET,
                                         .handler = &handleBtResult,
                                         .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &btTest);
    (void)httpd_register_uri_handler(server, &btResult);
    static const httpd_uri_t btPin = {.uri = "/api/pin",
                                      .method = HTTP_GET,
                                      .handler = &handlePin,
                                      .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &btPin);
#if CONFIG_DIGIRADIO_PIN_TEST
    // Line-test image: only the pin, BT and read-only pages, plus reboot
    // (back to the safe image). Nothing that writes flash, U14, U7 or NVS.
    static const httpd_uri_t pinExtra[] = {
        {.uri = "/api/suite/report", .method = HTTP_GET, .handler = &handleSuiteReport, .user_ctx = nullptr},
        {.uri = "/api/log", .method = HTTP_GET, .handler = &handleLog, .user_ctx = nullptr},
        {.uri = "/api/reboot", .method = HTTP_GET, .handler = &handleReboot, .user_ctx = nullptr},
#if CONFIG_DIGIRADIO_MEM_TEST
        // Memory-test image: U3, U7 and U14 read only.
        {.uri = "/api/mem/u3", .method = HTTP_GET, .handler = &handleMemU3, .user_ctx = nullptr},
        {.uri = "/api/mem/u7", .method = HTTP_GET, .handler = &handleMemU7, .user_ctx = nullptr},
        {.uri = "/api/mem/u7/result", .method = HTTP_GET, .handler = &handleMemU7Result, .user_ctx = nullptr},
        {.uri = "/api/eep/check", .method = HTTP_GET, .handler = &handleDspTest, .user_ctx = nullptr},
        {.uri = "/api/dsp/result", .method = HTTP_GET, .handler = &handleDspResult, .user_ctx = nullptr},
#endif
#if CONFIG_DIGIRADIO_I2S_TEST
        {.uri = "/api/i2s/run", .method = HTTP_GET, .handler = &handleI2sRun, .user_ctx = nullptr},
        {.uri = "/api/i2s/result", .method = HTTP_GET, .handler = &handleI2sResult, .user_ctx = nullptr},
        {.uri = "/api/bt/scan", .method = HTTP_GET, .handler = &handleBtScan, .user_ctx = nullptr},
        {.uri = "/api/bt/scan/result", .method = HTTP_GET, .handler = &handleBtScanResult, .user_ctx = nullptr},
        {.uri = "/api/bt/restore", .method = HTTP_GET, .handler = &handleBtRestore, .user_ctx = nullptr},
        {.uri = "/api/temp", .method = HTTP_GET, .handler = &handleTemp, .user_ctx = nullptr},
        {.uri = "/api/power", .method = HTTP_GET, .handler = &handlePower, .user_ctx = nullptr},
#endif
    };
    for (const auto& u : pinExtra) {
        (void)httpd_register_uri_handler(server, &u);
    }
    return;
#endif
    static const httpd_uri_t extra[] = {
        {.uri = "/api/si/test", .method = HTTP_GET, .handler = &handleSiTest, .user_ctx = nullptr},
        {.uri = "/api/si/result", .method = HTTP_GET, .handler = &handleSiResult, .user_ctx = nullptr},
        {.uri = "/api/fs/prepare", .method = HTTP_GET, .handler = &handleFsPrepare, .user_ctx = nullptr},
        {.uri = "/api/fs/result", .method = HTTP_GET, .handler = &handleFsResult, .user_ctx = nullptr},
        {.uri = "/api/dsp/test", .method = HTTP_GET, .handler = &handleDspTest, .user_ctx = nullptr},
        {.uri = "/api/board/esp-i2s", .method = HTTP_GET, .handler = &handleEspI2s, .user_ctx = nullptr},
        {.uri = "/api/suite/run", .method = HTTP_GET, .handler = &handleSuiteRun, .user_ctx = nullptr},
        {.uri = "/api/suite/report", .method = HTTP_GET, .handler = &handleSuiteReport, .user_ctx = nullptr},
        {.uri = "/api/u14/write", .method = HTTP_GET, .handler = &handleU14Write, .user_ctx = nullptr},
        {.uri = "/api/u14/result", .method = HTTP_GET, .handler = &handleU14Result, .user_ctx = nullptr},
        {.uri = "/api/eep/check", .method = HTTP_GET, .handler = &handleDspTest, .user_ctx = nullptr},
        {.uri = "/api/dsp/result", .method = HTTP_GET, .handler = &handleDspResult, .user_ctx = nullptr},
        {.uri = "/api/log", .method = HTTP_GET, .handler = &handleLog, .user_ctx = nullptr},
        {.uri = "/api/reboot", .method = HTTP_GET, .handler = &handleReboot, .user_ctx = nullptr},
    };
    for (const auto& u : extra) {
        (void)httpd_register_uri_handler(server, &u);
    }
    static const httpd_uri_t spiCheck = {.uri = "/api/spi/check",
                                         .method = HTTP_GET,
                                         .handler = &handleSpiCheck,
                                         .user_ctx = nullptr};
    (void)httpd_register_uri_handler(server, &spiCheck);
}

} // namespace

void run()
{
    if (gLogMagic != 0x10C0FFEEU || gLogHead >= sizeof(gLogRing)) {
        gLogHead = 0;
        gLogWrapped = false;
        gLogMagic = 0x10C0FFEEU;
    } else {
        static const char kMark[] = "\n===== restart, reason ";
        for (const char c : kMark) {
            if (c == 0) break;
            gLogRing[gLogHead] = c;
            gLogHead = (gLogHead + 1) % sizeof(gLogRing);
        }
        char r[24];
        std::snprintf(r, sizeof(r), "%d =====\n", static_cast<int>(esp_reset_reason()));
        for (const char* p = r; *p; ++p) {
            gLogRing[gLogHead] = *p;
            gLogHead = (gLogHead + 1) % sizeof(gLogRing);
        }
    }
    gPrevVprintf = esp_log_set_vprintf(&logHook);
    holdAnalogOff();
    initNvs();
#if CONFIG_DIGIRADIO_I2S_TEST
    // Before anything can arm it again: what a reset left in RTC memory.
    crash_record::takeOverAtBoot();
#endif
    if (board::pins::I2cSda != 51) {
        // Pad 61 left as a plain input, no pull: it must not load the bus.
        gpio_reset_pin(GPIO_NUM_51);
        gpio_set_direction(GPIO_NUM_51, GPIO_MODE_INPUT);
        gpio_set_pull_mode(GPIO_NUM_51, GPIO_FLOATING);
        ESP_LOGW(kTag, "I2C SDA on GPIO%d (wire), GPIO51 released",
                 board::pins::I2cSda);
    }

    // 3V3_DIGITAL only: the BQ25896 starts at 2048 mA.
    if (board_v2::initControlI2c()) {
        power_monitor::limitCharging();
    } else {
        ESP_LOGW(kTag, "I2C init failed: charge current not limited");
    }

    startWifi();
    startServer();
    loadFsLast();
#if !CONFIG_DIGIRADIO_PIN_TEST
    suiteResume();
#endif

#if CONFIG_DIGIRADIO_PIN_TEST
    // Line-test image: never confirmed. Any reset rolls back to the safe one.
    ESP_LOGW(kTag, "pin test image: NOT confirmed, rollback on next reset");
#else
    // This image is the known-good fallback: keep it even with rollback on.
    (void)esp_ota_mark_app_valid_cancel_rollback();
#endif

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(30000));
        ESP_LOGI(kTag, "alive — AP %s, home IP %s, analog off", gApSsid,
                 gStaIp);
    }
}

} // namespace safe_mode
