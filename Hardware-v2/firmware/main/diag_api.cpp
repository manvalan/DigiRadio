/**
 * @file     diag_api.cpp
 * @brief    GET /api/diag for the v2 board: every component, as JSON.
 *
 * Read only and safe while the radio plays: I2C probes and register reads,
 * two ADAU1452 status registers over SPI (the driver holds its own lock),
 * the boot status of the companion chips and the firmware figures. Each
 * check is "pass", "fail" or "skip"; "ok" is true when nothing failed.
 *
 * @author   Michele Bigi
 * @date     2026-12-20
 */
#include "diag_api.hpp"

#include "board_pins.hpp"
#include "board_v2.hpp"
#include "hardware_bootstrap.hpp"
#include "power_monitor.hpp"
#include "system_diag.hpp"

#include "driver/i2c_master.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "sdkconfig.h"

#include <cstdint>
#include <cstdio>
#include <string>

namespace diag_api {

namespace {

constexpr int kProbeTimeoutMs = 50;

class Report {
public:
    void add(const char* name, const char* status, const std::string& detail)
    {
        if (!first_) {
            checks_ += ',';
        }
        first_ = false;
        checks_ += R"({"name":")";
        checks_ += name;
        checks_ += R"(","status":")";
        checks_ += status;
        checks_ += R"(","detail":")";
        for (const char c : detail) {
            if (c == '"' || c == '\\') {
                checks_ += '\\';
            }
            if (static_cast<unsigned char>(c) >= 0x20U) {
                checks_ += c;
            }
        }
        checks_ += "\"}";
        if (std::string(status) == "fail") {
            ++failed_;
        } else if (std::string(status) == "pass") {
            ++passed_;
        } else {
            ++skipped_;
        }
    }
    void add(const char* name, bool pass, const std::string& detail)
    {
        add(name, pass ? "pass" : "fail", detail);
    }

    std::string checks_;
    int passed_ = 0;
    int failed_ = 0;
    int skipped_ = 0;

private:
    bool first_ = true;
};

/** i2c_master_probe on the S31 gives rare false acks and misses: vote. */
[[nodiscard]] bool probe(int addr)
{
    int hits = 0;
    for (int i = 0; i < 3; ++i) {
        if (i2c_master_probe(board_v2::i2cBus(), static_cast<std::uint16_t>(addr),
                             kProbeTimeoutMs) == ESP_OK) {
            ++hits;
        }
    }
    return hits >= 2;
}

[[nodiscard]] std::string fmt(const char* f, unsigned a, unsigned b = 0U, unsigned c = 0U)
{
    char out[128];
    std::snprintf(out, sizeof(out), f, a, b, c);
    return out;
}

} // namespace

std::string json()
{
    Report r;

    // ---- I2C control bus -------------------------------------------
    r.add("i2c_eeprom_24aa025e64", probe(board::pins::EepromAddr), "0x50");
    r.add("i2c_fuel_gauge_max17048", probe(board::pins::Max17048Addr), "0x36");
    r.add("i2c_charger_bq25896", probe(board::pins::Bq25896Addr), "0x6B");

    const std::string serial(
        hardware::HardwareBootstrap::deviceIdentity().serialNumber());
    r.add("eui64_serial", !serial.empty() && serial != "unknown", serial);

    // ---- Power ------------------------------------------------------
    const auto p = power_monitor::snapshot();
    if (!p.valid) {
        r.add("battery", "fail", "no valid reading from the fuel gauge yet");
    } else if (p.percent > 101U) {
        r.add("battery", "skip",
              fmt("no battery fitted (%u mV, %u%%)", p.millivolts, p.percent));
    } else {
        r.add("battery", "pass", fmt("%u mV, %u%%", p.millivolts, p.percent));
    }
    r.add("charger_fault", p.chargerFault == 0U,
          fmt("REG0C 0x%02x, status REG0B 0x%02x", p.chargerFault, p.chargerStatus));
    if (p.settingsRead) {
        const unsigned ichg = (p.reg04 & 0x7FU) * 64U;
        r.add("charger_current", ichg <= CONFIG_DIGIRADIO_CHARGE_CURRENT_MA,
              fmt("%u mA (limit %u mA)", ichg, CONFIG_DIGIRADIO_CHARGE_CURRENT_MA));
        r.add("charger_watchdog_off", (p.reg07 & 0x30U) == 0U,
              fmt("REG07 0x%02x", p.reg07));
    } else {
        r.add("charger_current", "fail", "REG04/REG07 not readable");
    }

    // ---- Companion chips ----------------------------------------------
    const auto chips = hardware::HardwareBootstrap::companionChipStatus();
    auto& dsp = board_v2::dsp();
    const auto core = dsp.readRegister(0xF405U);  // CORE_STATUS
    const auto pll = dsp.readRegister(0xF004U);   // PLL_LOCK
    const bool coreRunning = core && (*core == 1U || *core == 3U);
    const bool pllLocked = pll && (*pll & 1U) != 0U;
    r.add("adau1452_boot", chips.adau1701Ready, chips.adau1701Ready ? "program loaded" : "boot failed");
    r.add("adau1452_core", coreRunning,
          core ? fmt("CORE_STATUS 0x%04x", *core) : std::string("SPI read failed"));
    r.add("adau1452_pll", pllLocked,
          pll ? fmt("PLL_LOCK 0x%04x", *pll) : std::string("SPI read failed"));
    r.add("si4684", chips.si4684Ready, chips.si4684Ready ? "firmware loaded" : "boot failed");
    r.add("bt1058", chips.bt1035Ready, chips.bt1035Ready ? "answered at boot" : "boot failed");
    if (board_v2::espI2sDisabled()) {
        r.add("i2s_adau_to_esp32", "skip", "board option: ESP32 I2S link off");
    } else {
        r.add("i2s_adau_to_esp32", "pass", "link enabled");
    }

    // ---- Network ------------------------------------------------------
    wifi_ap_record_t ap{};
    const bool sta = esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
    char ip[16] = "";
    if (esp_netif_t* n = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"); n != nullptr) {
        esp_netif_ip_info_t info{};
        if (esp_netif_get_ip_info(n, &info) == ESP_OK && info.ip.addr != 0U) {
            std::snprintf(ip, sizeof(ip), IPSTR, IP2STR(&info.ip));
        }
    }
    {
        char d[96];
        std::snprintf(d, sizeof(d), "%s, RSSI %d dBm, %s",
                      sta ? reinterpret_cast<const char*>(ap.ssid) : "not connected",
                      sta ? ap.rssi : 0, ip[0] != '\0' ? ip : "no IP");
        r.add("wifi", sta && ip[0] != '\0', d);
    }

    // ---- Firmware -----------------------------------------------------
    const esp_app_desc_t* app = esp_app_get_description();
    char fw[512];
    std::snprintf(fw, sizeof(fw),
                  R"({"version":"%s","idf":"%s","built":"%s %s","reset_reason":%d,)"
                  R"("uptime_s":%llu,"heap_free":%u,"heap_min":%u,"psram_free":%u})",
                  app->version, esp_get_idf_version(), app->date, app->time,
                  static_cast<int>(esp_reset_reason()),
                  static_cast<unsigned long long>(esp_timer_get_time() / 1000000LL),
                  static_cast<unsigned>(esp_get_free_heap_size()),
                  static_cast<unsigned>(esp_get_minimum_free_heap_size()),
                  static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));

    std::string out = R"({"ok":)";
    out += r.failed_ == 0 ? "true" : "false";
    char sum[96];
    std::snprintf(sum, sizeof(sum), R"(,"passed":%d,"failed":%d,"skipped":%d,"serial":")",
                  r.passed_, r.failed_, r.skipped_);
    out += sum;
    out += serial;
    out += R"(","firmware":)";
    out += fw;
    out += R"(,"checks":[)";
    out += r.checks_;
    out += R"(],"system":)";
    out += power_monitor::systemJsonWithPower();
    out += '}';
    return out;
}

} // namespace diag_api
