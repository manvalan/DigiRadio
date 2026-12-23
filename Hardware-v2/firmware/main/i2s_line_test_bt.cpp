/**
 * @file    i2s_line_test_bt.cpp
 * @brief   Line-test image only: BT1058 lines through the ESP32-S31's own
 *          Bluetooth Classic, and the S/PDIF line. Plan:
 *          /mnt/project-files/i2s-linee/3-analisi-piano.md.
 *
 * Line 4 (DSP OUT0 -> BT1058 I2S in): the BT1058 as A2DP source (its
 * production role, MODCFG=1) streams to the ESP32 as A2DP sink; the DSP
 * test tone on and off must show up in the PCM the ESP32 decodes.
 * Line 5 (BT1058 I2S out -> DSP IN1): the BT1058 as A2DP sink (MODCFG=0),
 * the ESP32 as A2DP source sends a tone and then silence; the BT meters of
 * the DSP must follow.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 * SPDX-License-Identifier: Apache-2.0
 */

#include "sdkconfig.h"

#if CONFIG_DIGIRADIO_I2S_TEST

#include "i2s_line_test_bt.hpp"

#include "board_pins.hpp"
#include "board_v2.hpp"

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_a2dp_api.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs.h"
#include "i2s_journal.hpp"

#include "core/GainDb.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace i2s_line_test {

namespace {

constexpr char kTag[] = "i2s_bt";

// Criteria, as the other lines.
constexpr float kOnDb = -40.0F;
/** On/off contrast on the meters, per channel (as the other lines). */
constexpr float kContrastDb = 30.0F;
/** PCM from the A2DP decoder: silence is digital zero, so -70 is plenty. */
constexpr double kPcmOnDbfs = -40.0;
constexpr double kPcmOffDbfs = -70.0;
constexpr double kToneHz = 1000.0;
constexpr double kToneTolHz = 100.0;

constexpr int kVuBtL = 2;
constexpr int kVuBtR = 3;
constexpr int kSettleMs = 700;
constexpr int kCaptureMs = 1000;

// BT1058 UART, as /api/bt/test.
constexpr uart_port_t kUart = UART_NUM_1;
constexpr int kBaud = 115200;
constexpr int kBannerMs = 8000;
constexpr int kAnswerMs = 1500;
constexpr int kRebootMs = 6000;
constexpr int kConnectMs = 20000;
constexpr int kStartMs = 10000;
/** Speaker check: tone length and DSP master gain (tone -20 dB + this). */
constexpr int kSpeakerToneMs = 10000;
constexpr float kSpeakerGainDb = -20.0F;
constexpr std::size_t kMacHexLen = 12U;

// Event bits from the Bluedroid callbacks.
constexpr EventBits_t kConnected = 1U << 0;
constexpr EventBits_t kDisconnected = 1U << 1;
constexpr EventBits_t kStarted = 1U << 2;
constexpr EventBits_t kSrcReady = 1U << 3;
constexpr EventBits_t kInquiryDone = 1U << 4;

/** ESP32 inquiry: 10 x 1.28 s, the Bluetooth maximum is 48. */
constexpr int kInquiryUnits = 10;
constexpr int kInquiryWaitMs = 16000;
constexpr int kBtScanMs = 20000;

// --------------------------------------------------------------- BT1058

/** A setting the module's firmware does not have (it answers ERROR). */
const std::string kNa = "NA";

/** AT+PROFILE bits (Feasycom AT manual, profile table; 2b/Q1). */
constexpr int kProfileA2dpSink = 1 << 5;
constexpr int kProfileA2dpSource = 1 << 6;
constexpr int kProfileAvrcpController = 1 << 7;
constexpr int kProfileAvrcpTarget = 1 << 8;
/** profilo=N of the run; 0 = only the built-in values. */
int gChosenProfile = 0;
constexpr int kProfileSpp = 1 << 0;
constexpr int kProfileGattServer = 1 << 1;
constexpr int kProfileGattClient = 1 << 2;
constexpr int kProfileHfpAg = 1 << 4;
/** Classic source set of the AT manual = 343. */
constexpr int kProfileManualSource = kProfileSpp | kProfileGattServer | kProfileGattClient
                                     | kProfileHfpAg | kProfileA2dpSource | kProfileAvrcpTarget;
static_assert(kProfileManualSource == 343, "AT+PROFILE source set");

/** AT commands to the BT1058 over UART1; every line goes in the log. */
class Bt1058At {
public:
    [[nodiscard]] bool powerUp();
    /** Sends cmd, returns what follows "+key=" up to the line end. */
    [[nodiscard]] std::string query(const char* cmd, const char* key);
    /** As query, but kNa when the module answers ERROR (command not in its
     *  firmware, e.g. AT+MODCFG on V2.1.2), "" when it does not answer. */
    [[nodiscard]] std::string queryOrNa(const char* cmd, const char* key);
    /** Sends cmd and waits for OK. */
    [[nodiscard]] bool command(const std::string& cmd, int waitMs = kAnswerMs);
    /** Sends cmd, keeps reading until endTag or waitMs; returns all. */
    [[nodiscard]] std::string collect(const std::string& cmd, const char* endTag, int waitMs);
    /** Sends nothing, reads what the module says by itself until one of
     *  the tags or waitMs; returns all. */
    [[nodiscard]] std::string waitFor(const std::vector<std::string>& tags, int waitMs);
    /** AT+REBOOT, then AT until OK. */
    [[nodiscard]] bool reboot();
    [[nodiscard]] const std::string& log() const { return log_; }
    void note(const std::string& s) { log_ += s; }

private:
    std::string exchange(const std::string& cmd, int waitMs);
    std::string log_;
};

bool Bt1058At::powerUp()
{
    const auto rst = static_cast<gpio_num_t>(board::pins::BtReset);
    const auto sys = static_cast<gpio_num_t>(board::pins::BtSysCtrl);
    gpio_reset_pin(rst);
    gpio_reset_pin(sys);
    gpio_set_direction(rst, GPIO_MODE_OUTPUT);
    gpio_set_direction(sys, GPIO_MODE_OUTPUT);
    gpio_set_level(rst, 0);
    gpio_set_level(sys, 0);
    if (!uart_is_driver_installed(kUart)) {
        uart_config_t cfg = {};
        cfg.baud_rate = kBaud;
        cfg.data_bits = UART_DATA_8_BITS;
        cfg.parity = UART_PARITY_DISABLE;
        cfg.stop_bits = UART_STOP_BITS_1;
        cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        cfg.source_clk = UART_SCLK_DEFAULT;
        if (uart_driver_install(kUart, 2048, 0, 0, nullptr, 0) != ESP_OK
            || uart_param_config(kUart, &cfg) != ESP_OK) {
            log_ += "UART init fallita\n";
            return false;
        }
    }
    (void)uart_set_baudrate(kUart, kBaud);
    if (uart_set_pin(kUart, board::pins::BtUartTx, board::pins::BtUartRx,
                     UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
        log_ += "UART pin falliti\n";
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(2500));
    uart_flush_input(kUart);
    gpio_set_level(rst, 1);
    gpio_set_level(sys, 1);
    (void)exchange("", kBannerMs);
    return command("AT");
}

std::string Bt1058At::exchange(const std::string& cmd, int waitMs)
{
    if (!cmd.empty()) {
        log_ += ">> " + cmd + "\n";
        (void)uart_write_bytes(kUart, cmd.data(), cmd.size());
        (void)uart_write_bytes(kUart, "\r\n", 2);
    }
    std::string rx;
    std::array<char, 128> buf = {};
    const TickType_t end = xTaskGetTickCount() + pdMS_TO_TICKS(waitMs);
    while (xTaskGetTickCount() < end) {
        const int n = uart_read_bytes(kUart, buf.data(), buf.size(), pdMS_TO_TICKS(50));
        if (n > 0) {
            rx.append(buf.data(), static_cast<std::size_t>(n));
            if (!cmd.empty() && (rx.find("OK") != std::string::npos
                                 || rx.find("ERR") != std::string::npos)) {
                break;
            }
        }
    }
    log_ += rx;
    if (!rx.empty() && rx.back() != '\n') {
        log_ += "\n";
    }
    return rx;
}

std::string Bt1058At::collect(const std::string& cmd, const char* endTag, int waitMs)
{
    log_ += ">> " + cmd + "\n";
    (void)uart_write_bytes(kUart, cmd.data(), cmd.size());
    (void)uart_write_bytes(kUart, "\r\n", 2);
    std::string rx;
    std::array<char, 128> buf = {};
    const TickType_t end = xTaskGetTickCount() + pdMS_TO_TICKS(waitMs);
    while (xTaskGetTickCount() < end && rx.find(endTag) == std::string::npos
           && rx.find("ERR") == std::string::npos) {
        const int n = uart_read_bytes(kUart, buf.data(), buf.size(), pdMS_TO_TICKS(50));
        if (n > 0) {
            rx.append(buf.data(), static_cast<std::size_t>(n));
        }
    }
    log_ += rx + "\n";
    return rx;
}

std::string Bt1058At::waitFor(const std::vector<std::string>& tags, int waitMs)
{
    std::string rx;
    std::array<char, 128> buf = {};
    const TickType_t end = xTaskGetTickCount() + pdMS_TO_TICKS(waitMs);
    auto found = [&rx, &tags] {
        return std::any_of(tags.begin(), tags.end(),
                           [&rx](const std::string& t) { return rx.find(t) != std::string::npos; });
    };
    while (xTaskGetTickCount() < end && !found()) {
        const int n = uart_read_bytes(kUart, buf.data(), buf.size(), pdMS_TO_TICKS(50));
        if (n > 0) {
            rx.append(buf.data(), static_cast<std::size_t>(n));
        }
    }
    log_ += rx + "\n";
    return rx;
}

bool Bt1058At::command(const std::string& cmd, int waitMs)
{
    return exchange(cmd, waitMs).find("OK") != std::string::npos;
}

std::string Bt1058At::query(const char* cmd, const char* key)
{
    const std::string rx = exchange(cmd, kAnswerMs);
    const std::string tag = std::string("+") + key + "=";
    const auto at = rx.find(tag);
    if (at == std::string::npos) {
        return {};
    }
    const auto from = at + tag.size();
    const auto to = rx.find_first_of("\r\n", from);
    return rx.substr(from, to == std::string::npos ? std::string::npos : to - from);
}

std::string Bt1058At::queryOrNa(const char* cmd, const char* key)
{
    const std::string rx = exchange(cmd, kAnswerMs);
    const std::string tag = std::string("+") + key + "=";
    const auto at = rx.find(tag);
    if (at == std::string::npos) {
        return rx.find("ERROR") != std::string::npos ? kNa : std::string{};
    }
    const auto from = at + tag.size();
    const auto to = rx.find_first_of("\r\n", from);
    return rx.substr(from, to == std::string::npos ? std::string::npos : to - from);
}

bool Bt1058At::reboot()
{
    (void)exchange("AT+REBOOT", kAnswerMs);
    vTaskDelay(pdMS_TO_TICKS(kRebootMs));
    for (int i = 0; i < 5; ++i) {
        if (command("AT")) {
            return true;
        }
    }
    return false;
}

/** 12 hex digits from "00:02:5B:00:FF:03" or "00025B00FF03". */
[[nodiscard]] bool parseMac(const std::string& text, esp_bd_addr_t out, std::string& hex)
{
    hex.clear();
    for (const char c : text) {
        if (std::isxdigit(static_cast<unsigned char>(c)) != 0) {
            hex += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
    }
    if (hex.size() != 12U) {
        return false;
    }
    for (int i = 0; i < 6; ++i) {
        out[i] = static_cast<std::uint8_t>(std::stoul(hex.substr(i * 2, 2), nullptr, 16));
    }
    return true;
}

[[nodiscard]] std::string macHex(const std::uint8_t* m)
{
    char s[13];
    std::snprintf(s, sizeof(s), "%02X%02X%02X%02X%02X%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
    return s;
}

// ------------------------------------------------- ESP32 Bluetooth Classic

/** What the A2DP sink decoded while a capture window was open. */
struct PcmStats {
    std::atomic<bool> open{false};
    std::atomic<std::uint32_t> frames{0};
    double sumSq = 0.0;
    std::uint32_t crossings = 0;
    std::int16_t last = 0;
};

EventGroupHandle_t gEvents = nullptr;
/** Settings found at the start, readable through /api/i2s/result. */
char gFound[160] = "";
PcmStats gPcm;
std::atomic<std::uint32_t> gSinkRate{44100};
std::atomic<bool> gSrcTone{false};
double gSrcPhase = 0.0;

/** One device seen by the ESP32 inquiry. */
struct SeenDevice {
    std::string mac;
    std::string name;
    int rssi = 0;
    std::uint32_t cod = 0;
};

std::mutex gSeenLock;
std::vector<SeenDevice> gSeen;

[[nodiscard]] std::string eirName(std::uint8_t* eir)
{
    std::uint8_t len = 0;
    std::uint8_t* n = esp_bt_gap_resolve_eir_data(eir, ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME, &len);
    if (n == nullptr) {
        n = esp_bt_gap_resolve_eir_data(eir, ESP_BT_EIR_TYPE_SHORT_LOCAL_NAME, &len);
    }
    return n != nullptr ? std::string(reinterpret_cast<char*>(n), len) : std::string();
}

/** Merges one inquiry result into gSeen (same address: update). */
void noteDevice(const esp_bt_gap_cb_param_t::disc_res_param& r)
{
    SeenDevice d;
    char mac[18];
    std::snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", r.bda[0], r.bda[1],
                  r.bda[2], r.bda[3], r.bda[4], r.bda[5]);
    d.mac = mac;
    for (int i = 0; i < r.num_prop; ++i) {
        const esp_bt_gap_dev_prop_t& p = r.prop[i];
        if (p.type == ESP_BT_GAP_DEV_PROP_BDNAME) {
            d.name.assign(static_cast<char*>(p.val), static_cast<std::size_t>(p.len));
        } else if (p.type == ESP_BT_GAP_DEV_PROP_RSSI) {
            d.rssi = *static_cast<std::int8_t*>(p.val);
        } else if (p.type == ESP_BT_GAP_DEV_PROP_COD) {
            d.cod = *static_cast<std::uint32_t*>(p.val);
        } else if (p.type == ESP_BT_GAP_DEV_PROP_EIR && d.name.empty()) {
            d.name = eirName(static_cast<std::uint8_t*>(p.val));
        }
    }
    const std::lock_guard<std::mutex> lock(gSeenLock);
    for (auto& old : gSeen) {
        if (old.mac == d.mac) {
            old.rssi = d.rssi != 0 ? d.rssi : old.rssi;
            old.name = d.name.empty() ? old.name : d.name;
            return;
        }
    }
    gSeen.push_back(d);
}

void gapCallback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t* param)
{
    if (event == ESP_BT_GAP_DISC_RES_EVT) {
        noteDevice(param->disc_res);
    } else if (event == ESP_BT_GAP_DISC_STATE_CHANGED_EVT) {
        if (param->disc_st_chg.state == ESP_BT_GAP_DISCOVERY_STOPPED) {
            xEventGroupSetBits(gEvents, kInquiryDone);
        }
    } else if (event == ESP_BT_GAP_CFM_REQ_EVT) {
        (void)esp_bt_gap_ssp_confirm_reply(param->cfm_req.bda, true);
    } else if (event == ESP_BT_GAP_PIN_REQ_EVT) {
        esp_bt_pin_code_t pin = {'0', '0', '0', '0'};
        (void)esp_bt_gap_pin_reply(param->pin_req.bda, true, 4, pin);
    }
}

[[nodiscard]] std::uint32_t sbcRate(const esp_a2d_mcc_t& mcc)
{
    const auto sf = mcc.cie.sbc_info.samp_freq;
    if ((sf & ESP_A2D_SBC_CIE_SF_48K) != 0) {
        return 48000U;
    }
    if ((sf & ESP_A2D_SBC_CIE_SF_32K) != 0) {
        return 32000U;
    }
    if ((sf & ESP_A2D_SBC_CIE_SF_16K) != 0) {
        return 16000U;
    }
    return 44100U;
}

void a2dCallback(esp_a2d_cb_event_t event, esp_a2d_cb_param_t* p)
{
    if (event == ESP_A2D_CONNECTION_STATE_EVT) {
        const auto st = p->conn_stat.state;
        if (st == ESP_A2D_CONNECTION_STATE_CONNECTED) {
            xEventGroupSetBits(gEvents, kConnected);
        } else if (st == ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
            xEventGroupSetBits(gEvents, kDisconnected);
        }
    } else if (event == ESP_A2D_AUDIO_STATE_EVT) {
        if (p->audio_stat.state == ESP_A2D_AUDIO_STATE_STARTED) {
            xEventGroupSetBits(gEvents, kStarted);
        }
    } else if (event == ESP_A2D_AUDIO_CFG_EVT) {
        gSinkRate = sbcRate(p->audio_cfg.mcc);
    } else if (event == ESP_A2D_MEDIA_CTRL_ACK_EVT) {
        if (p->media_ctrl_stat.cmd == ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY
            && p->media_ctrl_stat.status == ESP_A2D_MEDIA_CTRL_ACK_SUCCESS) {
            xEventGroupSetBits(gEvents, kSrcReady);
        }
    }
}

/** Sink: 16-bit stereo PCM; only the left channel is measured. */
void sinkData(const std::uint8_t* buf, std::uint32_t len)
{
    if (!gPcm.open.load()) {
        return;
    }
    const auto* s = reinterpret_cast<const std::int16_t*>(buf);
    const std::uint32_t frames = len / 4U;
    for (std::uint32_t f = 0; f < frames; ++f) {
        const std::int16_t v = s[f * 2U];
        gPcm.sumSq += static_cast<double>(v) * v;
        gPcm.crossings += (v >= 0) != (gPcm.last >= 0) ? 1U : 0U;
        gPcm.last = v;
    }
    gPcm.frames.fetch_add(frames);
}

/** Source: 44.1 kHz 16-bit stereo, 1 kHz at -12 dBFS or digital zero. */
std::int32_t sourceData(std::uint8_t* buf, std::int32_t len)
{
    if (buf == nullptr || len <= 0) {
        return 0;
    }
    auto* s = reinterpret_cast<std::int16_t*>(buf);
    const std::int32_t frames = len / 4;
    const double step = 2.0 * M_PI * kToneHz / 44100.0;
    const bool tone = gSrcTone.load();
    for (std::int32_t f = 0; f < frames; ++f) {
        const auto v = tone ? static_cast<std::int16_t>(8192.0 * std::sin(gSrcPhase)) : 0;
        s[f * 2] = v;
        s[f * 2 + 1] = v;
        gSrcPhase = std::fmod(gSrcPhase + step, 2.0 * M_PI);
    }
    return frames * 4;
}

[[nodiscard]] bool waitBits(EventBits_t bits, int ms)
{
    return (xEventGroupWaitBits(gEvents, bits, pdTRUE, pdFALSE, pdMS_TO_TICKS(ms)) & bits) != 0;
}

/** Bluedroid up with Classic, SSP "just works". */
[[nodiscard]] bool btUp(Bt1058At& log)
{
    gEvents = gEvents != nullptr ? gEvents : xEventGroupCreate();
    // IDF 6.1.0 esp32s31 esp_bt.h: the default macro leaves four fields to
    // zero-initialisation (cca_drop_mode, cca_low_tx_pwr, mempool_size,
    // mempool_ops), which -Werror=missing-field-initializers rejects.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
    esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
#pragma GCC diagnostic pop
    esp_err_t e = esp_bt_controller_init(&cfg);
    e = e == ESP_OK ? esp_bt_controller_enable(BTDM_CONTROLLER_MODE_EFF) : e;
    e = e == ESP_OK ? esp_bluedroid_init() : e;
    e = e == ESP_OK ? esp_bluedroid_enable() : e;
    if (e != ESP_OK) {
        log.note(std::string("Bluetooth ESP32 non parte: ") + esp_err_to_name(e) + "\n");
        return false;
    }
    (void)esp_bt_gap_register_callback(&gapCallback);
    esp_bt_io_cap_t io = ESP_BT_IO_CAP_NONE;
    (void)esp_bt_gap_set_security_param(ESP_BT_SP_IOCAP_MODE, &io, sizeof(io));
    (void)esp_bt_gap_set_device_name("DigiRadio-I2S-test");
    (void)esp_a2d_register_callback(&a2dCallback);
    return true;
}

void btDown()
{
    (void)esp_bluedroid_disable();
    (void)esp_bluedroid_deinit();
    (void)esp_bt_controller_disable();
    (void)esp_bt_controller_deinit();
}

struct PcmReading {
    double dbfs = -200.0;
    double hz = 0.0;
    std::uint32_t frames = 0;
};

[[nodiscard]] PcmReading capturePcm()
{
    gPcm.sumSq = 0.0;
    gPcm.crossings = 0;
    gPcm.frames = 0;
    gPcm.open = true;
    vTaskDelay(pdMS_TO_TICKS(kCaptureMs));
    gPcm.open = false;
    vTaskDelay(pdMS_TO_TICKS(50));
    PcmReading r;
    r.frames = gPcm.frames.load();
    if (r.frames == 0U) {
        return r;
    }
    const double rms = std::sqrt(gPcm.sumSq / r.frames) / 32768.0;
    r.dbfs = rms > 0.0 ? 20.0 * std::log10(rms) : -200.0;
    r.hz = gPcm.crossings / 2.0 / (static_cast<double>(r.frames) / gSinkRate.load());
    return r;
}

// -------------------------------------------------------------- line 4

[[nodiscard]] std::string pcmText(const char* label, const PcmReading& r)
{
    char s[120];
    std::snprintf(s, sizeof(s), "%s: %lu campioni, %.1f dBFS, ~%.0f Hz\n", label,
                  static_cast<unsigned long>(r.frames), r.dbfs, r.hz);
    return s;
}

/** BT1058 as A2DP source to the ESP32 sink; DSP tone on, then off. */
void lineDspToBt(Bt1058At& at, const std::string& espMac, esp_bd_addr_t peer,
                 std::vector<LineVerdict>& out)
{
    const char* name = "4 DSP OUT0 -> BT1058 I2S in";
    if (esp_a2d_sink_init() != ESP_OK || esp_a2d_sink_register_data_callback(&sinkData) != ESP_OK) {
        out.push_back({name, LineResult::Fail, "A2DP sink dell'ESP32 non parte"});
        return;
    }
    (void)esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_GENERAL_DISCOVERABLE);
    xEventGroupClearBits(gEvents, kConnected | kStarted | kDisconnected);
    // The BT1058 manual connects a source to a speaker with AT+SCAN=1, then
    // AT+A2DPCONN=<MAC>, then waits for +A2DPSTAT=3: the scan first, so the
    // ESP32 (discoverable now) is in the module's list.
    const std::string seen = at.collect("AT+SCAN=1", "+SCAN=E", kBtScanMs);
    at.note(seen.find(espMac) != std::string::npos
                ? "l'ESP32 compare nella ricerca del BT1058\n"
                : "l'ESP32 NON compare nella ricerca del BT1058\n");
    (void)at.command("AT+A2DPCONN=" + espMac, kAnswerMs);
    std::string d;
    LineResult res = LineResult::Fail;
    if (!waitBits(kConnected, kConnectMs)) {
        d = "il BT1058 non si collega all'ESP32 (A2DP)";
    } else {
        (void)at.command("AT+A2DPAUDIO=1", kAnswerMs);
        if (!waitBits(kStarted, kStartMs)) {
            d = "collegato ma lo streaming non parte (AT+A2DPAUDIO=1)";
        } else {
            auto& dsp = board_v2::dsp();
            (void)dsp.setMuted(false);
            (void)dsp.setTestSignal(adau1452::TestSignal::Tone);
            vTaskDelay(pdMS_TO_TICKS(kSettleMs));
            const PcmReading on = capturePcm();
            (void)dsp.setTestSignal(adau1452::TestSignal::Off);
            vTaskDelay(pdMS_TO_TICKS(kSettleMs));
            const PcmReading off = capturePcm();
            (void)dsp.setMuted(true);
            d = pcmText("tono DSP 1 kHz", on) + pcmText("tono spento", off);
            const bool toneOk = on.dbfs > kPcmOnDbfs && std::fabs(on.hz - kToneHz) < kToneTolHz;
            res = toneOk && off.dbfs < kPcmOffDbfs ? LineResult::Pass : LineResult::Fail;
            if (on.frames == 0U) {
                d += "nessun campione dal BT1058";
            }
        }
        (void)at.command("AT+A2DPAUDIO=0", kAnswerMs);
    }
    (void)esp_a2d_sink_disconnect(peer);
    (void)waitBits(kDisconnected, 3000);
    (void)esp_a2d_sink_deinit();
    out.push_back({name, res, d});
}

// -------------------------------------------------------------- line 5

[[nodiscard]] std::pair<float, float> btVu()
{
    vTaskDelay(pdMS_TO_TICKS(kSettleMs));
    auto vu = board_v2::dsp().readVu();
    return vu ? std::pair<float, float>{(*vu)[kVuBtL], (*vu)[kVuBtR]}
              : std::pair<float, float>{-200.0F, -200.0F};
}

[[nodiscard]] std::string vuText(const char* label, std::pair<float, float> v)
{
    char s[96];
    std::snprintf(s, sizeof(s), "%s: VU BT L %.0f R %.0f dB\n", label, v.first, v.second);
    return s;
}

/** ESP32 as A2DP source to the BT1058 sink; tone, then silence. */
/** ESP32 source to BT1058 sink; on board 1 (22/12) the ESP32-side connect
 *  never completed, so the BT1058 is then asked to connect itself, the way
 *  that worked for line 4. Which side succeeded goes in the report. */
[[nodiscard]] std::string connectSink(Bt1058At& at, esp_bd_addr_t bt, const std::string& espMac)
{
    (void)esp_a2d_source_connect(bt);
    if (waitBits(kConnected, kConnectMs)) {
        return "collegato dall'ESP32\n";
    }
    (void)esp_a2d_source_disconnect(bt);
    vTaskDelay(pdMS_TO_TICKS(kAnswerMs));
    xEventGroupClearBits(gEvents, kConnected | kDisconnected);
    (void)at.command("AT+A2DPCONN=" + espMac, kAnswerMs);
    if (waitBits(kConnected, kConnectMs)) {
        return "collegato dal BT1058 (AT+A2DPCONN); dall'ESP32 non si chiudeva\n";
    }
    return {};
}

void lineBtToDsp(Bt1058At& at, esp_bd_addr_t bt, const std::string& espMac,
                 std::vector<LineVerdict>& out)
{
    const char* name = "5 BT1058 I2S out -> DSP IN1";
    gSrcTone = false;
    if (esp_a2d_source_init() != ESP_OK
        || esp_a2d_source_register_data_callback(&sourceData) != ESP_OK) {
        out.push_back({name, LineResult::Fail, "A2DP source dell'ESP32 non parte"});
        return;
    }
    xEventGroupClearBits(gEvents, kConnected | kStarted | kDisconnected | kSrcReady);
    std::string d = connectSink(at, bt, espMac);
    LineResult res = LineResult::Fail;
    if (d.empty()) {
        d = "BT1058 in modo sink: non si collega né dall'ESP32 né con AT+A2DPCONN";
    } else {
        (void)esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY);
        (void)waitBits(kSrcReady, kStartMs);
        (void)esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_START);
        if (!waitBits(kStarted, kStartMs)) {
            d = "collegato ma lo streaming non parte";
        } else {
            gSrcTone = true;
            const auto on = btVu();
            gSrcTone = false;
            const auto off = btVu();
            d += vuText("tono ESP32 1 kHz via A2DP", on) + vuText("silenzio", off);
            const bool onOk = on.first > kOnDb && on.second > kOnDb;
            const bool offOk = on.first - off.first >= kContrastDb
                               && on.second - off.second >= kContrastDb;
            res = onOk && offOk ? LineResult::Pass : LineResult::Fail;
            if (!onOk && !offOk) {
                d += "livello uguale nei due casi: linea flottante";
            }
        }
        (void)esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_SUSPEND);
        (void)esp_a2d_source_disconnect(bt);
        (void)waitBits(kDisconnected, 3000);
    }
    (void)esp_a2d_source_deinit();
    out.push_back({name, res, d});
}

[[nodiscard]] std::string espInquiry(Bt1058At& log);
[[nodiscard]] std::string bt1058Scan(Bt1058At& at);

// -------------------------------------------------------------- driver

/** The settings the test may change, as read at the start. kNa = the
 *  module's firmware has no such setting (never written, never compared).
 *  V2.1.0 (board 1) has MODCFG; V2.1.2 (board 3) has no MODCFG and picks
 *  its roles with the AT+PROFILE bits. */
struct BtSettings {
    std::string name;
    std::string mod;
    std::string aux;
    std::string i2s;
    std::string prof;
};

[[nodiscard]] bool has(const std::string& v)
{
    return !v.empty() && v != kNa;
}

/** Write cmd=value only for a setting the module has and that differs. */
void putBack(Bt1058At& at, const char* cmd, const char* key, const std::string& value)
{
    if (has(value) && at.queryOrNa(cmd, key) != value) {
        (void)at.command(std::string(cmd) + "=" + value);
    }
}

/** Every setting the module has reads back as given (kNa ones skipped). */
[[nodiscard]] bool readsBack(Bt1058At& at, const BtSettings& v)
{
    auto same = [&](const char* cmd, const char* key, const std::string& want) {
        return !has(want) || at.queryOrNa(cmd, key) == want;
    };
    return at.query("AT+NAME", "NAME") == v.name && same("AT+MODCFG", "MODCFG", v.mod)
           && same("AT+AUXCFG", "AUXCFG", v.aux) && same("AT+I2SCFG", "I2SCFG", v.i2s)
           && same("AT+PROFILE", "PROFILE", v.prof);
}

/** V2.1.2: source role by AT+PROFILE: the manual's source set (343),
 *  then the starting value with source on and sink off (203). AUXCFG 3 = I2S input, I2SCFG 35. Every answer is
 *  in the AT log. */
[[nodiscard]] bool setSourceByProfile(Bt1058At& at, int profile)
{
    // Feasycom support (Aug. 2026, before V2.1.2): "A2DP Source and A2DP
    // Sink cannot operate simultaneously (you can configure this with
    // AT+PROFILE)". So source ON and sink OFF (171 -> 203); then also AVRCP
    // Target in place of Controller, the usual pair for a source (-> 331).
    // The BT1058 AT manual (AT+PROFILE) lists the source set: SPP, GATTS,
    // GATTC, HFP-AG, A2DP-SOURCE, AVRCP-TARGET = 343 (6-bt1058-v212-
    // ricerca.md). That first; then the starting value with only the A2DP
    // bits swapped (171 -> 203).
    // A value chosen by us (/api/i2s/run?profilo=N, e.g. from Feasycom)
    // goes first; 331 = 203 with AVRCP Target in place of Controller.
    const int sourceOnly = (profile | kProfileA2dpSource) & ~kProfileA2dpSink;
    const int withTarget = (sourceOnly & ~kProfileAvrcpController) | kProfileAvrcpTarget;
    const int tries[4] = {gChosenProfile, kProfileManualSource, sourceOnly, withTarget};
    for (const int p : tries) {
        if (p <= 0) {
            continue;
        }
        at.note("provo AT+PROFILE=" + std::to_string(p) + "\n");
        const bool sent = at.command("AT+PROFILE=" + std::to_string(p));
        (void)at.command("AT+AUXCFG=3");
        (void)at.command("AT+I2SCFG=35");
        if (!sent || !at.reboot()) {
            continue;
        }
        const std::string back = at.query("AT+PROFILE", "PROFILE");
        at.note("PROFILE riletto: " + back + "\n");
        if (!back.empty() && (std::atoi(back.c_str()) & kProfileA2dpSource) != 0) {
            return true;
        }
    }
    return false;
}

/** MODCFG to the wanted role (AUXCFG 3 and I2SCFG 35 checked), one reboot.
 *  V2.1.0 only (modules with MODCFG). */
[[nodiscard]] bool setRole(Bt1058At& at, const char* mod)
{
    // AUXCFG picks the audio INPUT of the source role. On board 1 (22/12)
    // AT+AUXCFG=3 answered ERROR in sink mode, so the sink role only sets
    // MODCFG and I2SCFG and leaves AUXCFG as it is (3 from the source role).
    const bool source = std::strcmp(mod, "1") == 0;
    const bool same = at.query("AT+MODCFG", "MODCFG") == mod
                      && (!source || at.query("AT+AUXCFG", "AUXCFG") == "3")
                      && at.query("AT+I2SCFG", "I2SCFG") == "35";
    if (same) {
        return true;
    }
    bool sent = at.command(std::string("AT+MODCFG=") + mod);
    if (source) {
        sent = sent && at.command("AT+AUXCFG=3");
    }
    sent = sent && at.command("AT+I2SCFG=35");
    return sent && at.reboot() && at.query("AT+MODCFG", "MODCFG") == mod;
}

/** Puts name and every setting the module has back, drops the ESP32
 *  pairing; true once the module reads back exactly the values given. */
/** Index of mac in an AT+PLIST answer ("+PLIST=1,320,08F0B67B823E,name"
 *  on V2.1.2), or "" when it is not listed. */
[[nodiscard]] std::string plistIndex(const std::string& list, const std::string& mac)
{
    const auto at = list.find(mac);
    if (at == std::string::npos) {
        return {};
    }
    const auto line = list.rfind("+PLIST=", at);
    if (line == std::string::npos) {
        return {};
    }
    const auto from = line + std::strlen("+PLIST=");
    return list.substr(from, list.find(',', from) - from);
}

/** Drops mac from the module's pairing list, checked by reading the list
 *  back. Board 3 (22/12): AT+PLIST=<mac> sent while the speaker was still
 *  connected answered OK and left it listed, so the links go down first
 *  (AT+DSCA), then the MAC form, then the index form of the AT manual. */
[[nodiscard]] bool unpair(Bt1058At& at, const std::string& mac)
{
    (void)at.command("AT+DSCA", kAnswerMs);
    (void)at.waitFor({"+A2DPSTAT=1"}, kAnswerMs * 2);
    std::string arg = mac;
    for (int i = 0; i < 2 && !arg.empty(); ++i) {
        (void)at.command("AT+PLIST=" + arg);
        const std::string list = at.collect("AT+PLIST", "+PLIST=E", kAnswerMs * 2);
        arg = plistIndex(list, mac);
        if (arg.empty()) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool restore(Bt1058At& at, const BtSettings& was, const std::string& peerMac,
                           bool keepPeer = false)
{
    // "000000000000": the phone test keeps the phone paired on purpose.
    // keepPeer: the peer was in the module's pairing list before the test
    // (board 3, 23/12: the speaker test dropped the Edifier the user had
    // paired). A pairing that was there before is never removed.
    const bool keep = keepPeer || peerMac == "000000000000";
    bool unpaired = keep || unpair(at, peerMac);
    if (!readsBack(at, was)) {
        // Role first (MODCFG or PROFILE): AUXCFG is refused while the
        // module is a sink (board 1, 22/12).
        putBack(at, "AT+MODCFG", "MODCFG", was.mod);
        putBack(at, "AT+PROFILE", "PROFILE", was.prof);
        putBack(at, "AT+I2SCFG", "I2SCFG", was.i2s);
        (void)at.reboot();
        if (has(was.aux) && at.queryOrNa("AT+AUXCFG", "AUXCFG") != was.aux) {
            (void)at.command("AT+AUXCFG=" + was.aux);
            (void)at.reboot();
        }
    }
    // Name LAST: a role change with reboot put the default name back on
    // board 1 (22/12, FSC-BT1058-FF03). ",0": no address suffix, as v1
    // (Bt1035At.cpp:154). Feasycom keeps AT+NAME across reboots.
    if (!was.name.empty() && at.query("AT+NAME", "NAME") != was.name) {
        (void)at.command("AT+NAME=" + was.name + ",0");
    }
    // After the reboot nothing is connected: one more try if needed.
    unpaired = unpaired || unpair(at, peerMac);
    if (keepPeer) {
        at.note("abbinamento con " + peerMac + " c'era prima della prova: lasciato\n");
    } else if (!keep) {
        at.note(unpaired ? "abbinamento con " + peerMac + " tolto dal BT1058 (lista riletta)\n"
                         : "ATTENZIONE: " + peerMac
                               + " resta nella lista abbinamenti del BT1058\n");
    }
    const bool ok = readsBack(at, was);
    at.note(ok ? "impostazioni e nome BT1058 come all'inizio (riletti)\n"
               : "ATTENZIONE: il BT1058 non rilegge i valori iniziali\n");
    return ok;
}

// The starting values live in the NVS of the board (namespace of this
// image only, never read by the safe firmware) from before the first change
// until they are read back after the restore. A test that stops half way
// leaves them there, and the next /api/i2s/run or /api/bt/restore puts the
// module back first.
constexpr char kNvsNs[] = "i2s_bt1058";
constexpr char kKeys[5][8] = {"name", "mod", "aux", "i2s", "prof"};

[[nodiscard]] bool saveStart(const BtSettings& was)
{
    nvs_handle_t h = 0;
    if (nvs_open(kNvsNs, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    const std::string* v[5] = {&was.name, &was.mod, &was.aux, &was.i2s, &was.prof};
    bool ok = true;
    for (int i = 0; i < 5; ++i) {
        ok = ok && nvs_set_str(h, kKeys[i], v[i]->c_str()) == ESP_OK;
    }
    ok = ok && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

[[nodiscard]] bool loadStart(BtSettings& was)
{
    nvs_handle_t h = 0;
    if (nvs_open(kNvsNs, NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    std::string* v[5] = {&was.name, &was.mod, &was.aux, &was.i2s, &was.prof};
    bool ok = true;
    for (int i = 0; i < 5 && ok; ++i) {
        char buf[64] = {};
        std::size_t len = sizeof(buf);
        // "prof" is missing in records of older test images: not there.
        const esp_err_t err = nvs_get_str(h, kKeys[i], buf, &len);
        ok = err == ESP_OK || (i == 4 && err == ESP_ERR_NVS_NOT_FOUND);
        *v[i] = err == ESP_OK ? std::string(buf) : kNa;
    }
    nvs_close(h);
    return ok && !was.mod.empty();
}

void clearStart()
{
    nvs_handle_t h = 0;
    if (nvs_open(kNvsNs, NVS_READWRITE, &h) == ESP_OK) {
        (void)nvs_erase_all(h);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

[[nodiscard]] std::string espBtMac()
{
    std::uint8_t mine[6] = {};
    (void)esp_read_mac(mine, ESP_MAC_BT);
    return macHex(mine);
}

/** A record left by an interrupted run: restore it, clear it once read back. */
[[nodiscard]] bool restorePending(Bt1058At& at)
{
    BtSettings left;
    if (!loadStart(left)) {
        return true;
    }
    at.note("trovati i valori di una prova interrotta, li rimetto: nome " + left.name
            + ", MODCFG " + left.mod + ", AUXCFG " + left.aux + ", I2SCFG " + left.i2s
            + ", PROFILE " + left.prof + "\n");
    if (!restore(at, left, espBtMac())) {
        return false;
    }
    clearStart();
    return true;
}

/** Reads the starting values; "" in the result names what failed. */
[[nodiscard]] BtSettings readStart(Bt1058At& at)
{
    at.note("firmware: " + at.query("AT+VER", "VER") + "\n");
    BtSettings was{at.query("AT+NAME", "NAME"), at.queryOrNa("AT+MODCFG", "MODCFG"),
                   at.queryOrNa("AT+AUXCFG", "AUXCFG"), at.query("AT+I2SCFG", "I2SCFG"),
                   at.queryOrNa("AT+PROFILE", "PROFILE")};
    const std::string found = "nome " + was.name + ", MODCFG " + was.mod + ", AUXCFG "
                              + was.aux + ", I2SCFG " + was.i2s + ", PROFILE " + was.prof;
    at.note("trovato: " + found + "\n");
    std::snprintf(gFound, sizeof(gFound), "BT1058 prima della prova: %s", found.c_str());
    return was;
}

/** "" = no answer: nothing could be put back, so no change. kNa = the
 *  firmware has no such setting: fine, but a role setting is needed
 *  (MODCFG on V2.1.0, PROFILE on V2.1.2). Then saved in NVS. */
[[nodiscard]] bool startUsable(const BtSettings& was, std::string& why)
{
    const bool roleKnown = has(was.mod) || has(was.prof);
    if (was.name.empty() || was.mod.empty() || was.aux.empty() || was.i2s.empty()
        || was.prof.empty() || !roleKnown) {
        why = "impostazioni iniziali non lette tutte, il BT1058 non viene toccato\n";
        return false;
    }
    if (!saveStart(was)) {
        why = "valori iniziali non salvati in NVS: il BT1058 non viene toccato\n";
        return false;
    }
    return true;
}

/** Receiver with I2S out on: MODCFG=0 (V2.1.0) or the starting PROFILE
 *  (sink) plus I2SCFG=35 (V2.1.2), read back after the reboot. */
[[nodiscard]] bool setSink(Bt1058At& at, const BtSettings& was)
{
    if (has(was.mod)) {
        return setRole(at, "0");
    }
    return at.command("AT+PROFILE=" + was.prof) && at.command("AT+I2SCFG=35") && at.reboot()
           && at.query("AT+I2SCFG", "I2SCFG") == "35";
}

constexpr int kPhoneReportEveryS = 10;
constexpr float kPhoneFloorDb = -200.0F;

[[nodiscard]] adau1452::VuLevels readVuNow()
{
    adau1452::VuLevels v{};
    v.fill(kPhoneFloorDb);
    if (auto vu = board_v2::dsp().readVu(); vu) {
        v = *vu;
    }
    return v;
}

[[nodiscard]] std::string twoDb(const char* f, float a, float b)
{
    char line[96];
    std::snprintf(line, sizeof(line), f, static_cast<double>(a), static_cast<double>(b));
    return line;
}

// ---------------------------------------------------------- speaker

/** "A0:9A:8E:85:C6:BF", "a09a8e85c6bf" -> "A09A8E85C6BF"; "" if not a MAC.
 *  A '%' (URL-encoded ':') is refused rather than guessed. */
[[nodiscard]] std::string speakerMac(const std::string& in)
{
    std::string mac;
    for (const char c : in) {
        if (c == ':' || c == '-') {
            continue;
        }
        if (std::isxdigit(static_cast<unsigned char>(c)) == 0) {
            return {};
        }
        mac += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return mac.size() == kMacHexLen ? mac : std::string{};
}

/** True when one of the "+SCAN=" lines of an AT+SCAN answer names mac.
 *  Other lines do not count: on board 3 (23/12) a "+HFPCONN=<mac>" in the
 *  same answer made the report say the speaker was seen in the scan. */
[[nodiscard]] bool scanSees(const std::string& answer, const std::string& mac)
{
    std::size_t from = 0;
    while ((from = answer.find("+SCAN=", from)) != std::string::npos) {
        const auto end = answer.find('\n', from);
        if (answer.substr(from, end - from).find(mac) != std::string::npos) {
            return true;
        }
        from = end == std::string::npos ? answer.size() : end;
    }
    return false;
}

/** What the module sent since the last AT+REBOOT (all of it if none):
 *  links and states from before a reboot are gone after it. Verifica 1,
 *  23/12: a +A2DPSTAT=5 from before the reboot into the source role gave
 *  a false PASS. */
[[nodiscard]] std::string sinceLastReboot(const std::string& log)
{
    const auto at = log.rfind(">> AT+REBOOT");
    return at == std::string::npos ? log : log.substr(at);
}

/** The last "+A2DPSTAT=<n>" the module sent (0 if none). */
[[nodiscard]] int lastA2dpStat(const std::string& log)
{
    const auto at = log.rfind("+A2DPSTAT=");
    if (at == std::string::npos) {
        return 0;
    }
    return std::atoi(log.c_str() + at + std::strlen("+A2DPSTAT="));
}

/** The module is already linked to mac by itself (it reconnects to a
 *  paired speaker after every reboot): "+A2DPDEV=<mac>" seen and the last
 *  A2DP state 3, 4 or 5. Board 3, 23/12: AT+A2DPCONN then answered ERROR
 *  and the tone never played. */
[[nodiscard]] bool alreadyLinked(const std::string& log, const std::string& mac)
{
    const std::string now = sinceLastReboot(log);
    const int st = lastA2dpStat(now);
    return now.find("+A2DPDEV=" + mac) != std::string::npos && st >= 3 && st <= 5;
}

/** "+PLIST=" lines of the module's pairing list name mac. A list that
 *  does not end with "+PLIST=E" (no answer, cut) counts as "paired": when
 *  in doubt, nothing is dropped. */
[[nodiscard]] bool pairedNow(Bt1058At& at, const std::string& mac, std::string& d)
{
    const std::string list = at.collect("AT+PLIST", "+PLIST=E", kAnswerMs * 2);
    if (list.find("+PLIST=E") == std::string::npos) {
        d += "lista abbinamenti del BT1058 non letta: non tolgo nessun abbinamento\n";
        return true;
    }
    const bool paired = !plistIndex(list, mac).empty();
    d += paired ? "la cassa è già nella lista abbinamenti del BT1058: resterà\n"
                : "la cassa non è nella lista abbinamenti del BT1058\n";
    return paired;
}

/** BT1058 (source) to the speaker: scan, connect, start the stream, DSP
 *  tone at kSpeakerGainDb for kSpeakerToneMs. PASS on +A2DPSTAT=5. */
[[nodiscard]] LineResult speakerStream(Bt1058At& at, const std::string& mac, bool paired,
                                       std::string& d)
{
    std::string conn;
    if (paired && !alreadyLinked(at.log(), mac)) {
        // A paired speaker reconnects by itself after the reboot into the
        // source role: let it, rather than scan and AT+A2DPCONN over it.
        (void)at.waitFor({"+A2DPSTAT=3", "+A2DPSTAT=4", "+A2DPSTAT=5"}, kConnectMs);
    }
    if (alreadyLinked(at.log(), mac)) {
        // Use the link the module made by itself: no scan, no AT+A2DPCONN.
        conn = "+A2DPSTAT=" + std::to_string(lastA2dpStat(sinceLastReboot(at.log())));
        d += "la cassa era già collegata al BT1058 (" + conn
             + "): uso il collegamento esistente, niente ricerca né AT+A2DPCONN\n";
    } else {
        const std::string seen = at.collect("AT+SCAN=1", "+SCAN=E", kBtScanMs);
        d += scanSees(seen, mac) ? "la cassa compare nella ricerca del BT1058\n"
                                 : "la cassa NON compare nella ricerca del BT1058\n";
        (void)at.command("AT+A2DPCONN=" + mac, kAnswerMs);
        conn = at.waitFor({"+A2DPSTAT=3", "+A2DPSTAT=4", "+A2DPSTAT=5"}, kConnectMs);
    }
    const bool linked = conn.find("+A2DPSTAT=3") != std::string::npos
                        || conn.find("+A2DPSTAT=4") != std::string::npos
                        || conn.find("+A2DPSTAT=5") != std::string::npos;
    if (!linked) {
        d += "il BT1058 non si collega alla cassa (nessun +A2DPSTAT=3)\n";
        return LineResult::Fail;
    }
    auto& dsp = board_v2::dsp();
    const auto low = core::GainDb::tryFromDb(kSpeakerGainDb);
    if (low) {
        (void)dsp.setMasterVolume(*low, *low);
    }
    (void)dsp.setMuted(false);
    (void)dsp.setTestSignal(adau1452::TestSignal::Tone);
    // V2.1.2 answers ERROR to AT+A2DPAUDIO=1 and streams anyway (board 3,
    // 22/12): the verdict is +A2DPSTAT=5, not the answer.
    (void)at.command("AT+A2DPAUDIO=1", kAnswerMs);
    // Streaming = the module's own last state since the reboot is 5, read
    // after AT+A2DPAUDIO=1 (waiting for it if not there yet); never a state
    // copied from earlier.
    if (lastA2dpStat(sinceLastReboot(at.log())) != 5) {
        (void)at.waitFor({"+A2DPSTAT=5"}, kStartMs);
    }
    const bool streaming = lastA2dpStat(sinceLastReboot(at.log())) == 5;
    if (streaming) {
        d += "streaming verso la cassa (+A2DPSTAT=5): tono 1 kHz per 10 s\n";
        vTaskDelay(pdMS_TO_TICKS(kSpeakerToneMs));
    } else {
        d += "collegato, ma lo streaming non parte (nessun +A2DPSTAT=5)\n";
    }
    (void)dsp.setTestSignal(adau1452::TestSignal::Off);
    (void)dsp.setMuted(true);
    (void)at.command("AT+A2DPAUDIO=0", kAnswerMs);
    return streaming ? LineResult::Pass : LineResult::Fail;
}

void speakerLine(std::vector<LineVerdict>& out, const std::string& macIn)
{
    const char* name = "4 DSP OUT0 -> BT1058 -> cassa Bluetooth";
    const std::string mac = speakerMac(macIn);
    if (mac.empty()) {
        out.push_back({name, LineResult::Fail,
                       "MAC della cassa non valido: 12 cifre esadecimali, anche con ':' "
                       "(niente %3A); il BT1058 non è stato toccato"});
        return;
    }
    Bt1058At at;
    if (!at.powerUp()) {
        out.push_back({name, LineResult::Fail, "il BT1058 non risponde agli AT\n" + at.log()});
        return;
    }
    if (!restorePending(at)) {
        out.push_back({name, LineResult::Skip,
                       "ripristino di una prova interrotta non riuscito: nessun'altra modifica\n"
                           + at.log()});
        return;
    }
    const BtSettings was = readStart(at);
    std::string d;
    if (!startUsable(was, d)) {
        out.push_back({name, LineResult::Skip, d + at.log()});
        return;
    }
    // Read before any change: a pairing that is there now stays at the end.
    const bool pairedBefore = pairedNow(at, mac, d);
    // No NVS copy needed: an interrupted run is put back by
    // restorePending(), which only drops the ESP32's pairing, never this one.
    i2s_journal::step("linea 4 verso la cassa");
    const bool byProfile = !has(was.mod);
    const bool source = byProfile ? setSourceByProfile(at, std::atoi(was.prof.c_str()))
                                  : setRole(at, "1");
    const LineResult res = source ? speakerStream(at, mac, pairedBefore, d) : LineResult::Fail;
    if (!source) {
        d += "il BT1058 non va in modo sorgente\n";
    }
    i2s_journal::step("ripristino BT1058");
    // restore() drops the speaker's pairing (AT+PLIST=<mac>) only when it
    // was not there before the test, and reboots the module into its
    // starting role, which also ends the link.
    if (restore(at, was, mac, pairedBefore)) {
        clearStart();
    }
    out.push_back({name, res, d + "\nregistro AT del BT1058:\n" + at.log()});
}

void phoneLine(std::vector<LineVerdict>& out, int seconds)
{
    const char* name = "5 BT1058 I2S out -> DSP IN1 (telefono)";
    Bt1058At at;
    if (!at.powerUp() || !restorePending(at)) {
        out.push_back({name, LineResult::Fail, "BT1058 non risponde o ripristino fallito\n" + at.log()});
        return;
    }
    const BtSettings was = readStart(at);
    std::string why;
    if (!startUsable(was, why)) {
        out.push_back({name, LineResult::Skip, why + at.log()});
        return;
    }
    std::string d;
    LineResult res = LineResult::Fail;
    if (!setSink(at, was) || !at.command("AT+PAIR=1")) {
        d = "il BT1058 non va in ricezione con l'I2S acceso\n";
    } else {
        d = "BT1058 visibile in ricezione per " + std::to_string(seconds)
            + " s: collegare il telefono e far partire la musica\n";
        const auto quiet = readVuNow();
        float maxL = kPhoneFloorDb;
        float maxR = kPhoneFloorDb;
        for (int s = 1; s <= seconds; ++s) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            const auto v = readVuNow();
            maxL = std::max(maxL, v[kVuBtL]);
            maxR = std::max(maxR, v[kVuBtR]);
            if (s % kPhoneReportEveryS == 0) {
                d += "  " + std::to_string(s) + " s:" + twoDb(" IN1 L %.0f R %.0f dB\n", v[kVuBtL], v[kVuBtR]);
            }
        }
        d += twoDb("silenzio all'inizio: L %.0f R %.0f dB; ", quiet[kVuBtL], quiet[kVuBtR]);
        d += twoDb("massimo con il telefono: L %.0f R %.0f dB\n", maxL, maxR);
        const bool loud = maxL > kOnDb && maxR > kOnDb;
        const bool contrast = maxL - quiet[kVuBtL] >= kContrastDb
                              && maxR - quiet[kVuBtR] >= kContrastDb;
        res = loud && contrast ? LineResult::Pass : LineResult::Fail;
        d += loud ? "" : "musica non arrivata su IN1 (telefono non collegato o linea ferma)\n";
    }
    // The phone stays in the BT1058 pairing list (Michele may want it);
    // the list is written in the AT log for the record.
    at.note("abbinamenti del BT1058 a fine prova:\n"
            + at.collect("AT+PLIST", "+PLIST=E", kAnswerMs * 2));
    if (restore(at, was, "000000000000")) {
        clearStart();
    }
    out.push_back({name, res, d + "\nregistro AT del BT1058:\n" + at.log()});
}

void btLines(std::vector<LineVerdict>& out)
{
    Bt1058At at;
    if (!at.powerUp()) {
        out.push_back({"4-5 BT1058", LineResult::Fail, "il BT1058 non risponde agli AT\n" + at.log()});
        return;
    }
    if (!restorePending(at)) {
        out.push_back({"4-5 BT1058", LineResult::Skip,
                       "ripristino di una prova interrotta non riuscito: nessun'altra modifica\n"
                           + at.log()});
        return;
    }
    const BtSettings was = readStart(at);
    std::string why;
    if (!startUsable(was, why)) {
        out.push_back({"4-5 BT1058", LineResult::Skip, why + at.log()});
        return;
    }
    esp_bd_addr_t bt = {};
    std::string btHex;
    const std::string espMac = espBtMac();
    if (!parseMac(at.query("AT+ADDR", "ADDR"), bt, btHex) || !btUp(at)) {
        clearStart();  // nothing was changed yet
        out.push_back({"4-5 BT1058", LineResult::Fail, "indirizzo BT1058 o Bluetooth ESP32\n" + at.log()});
        return;
    }
    at.note("ESP32 BT " + espMac + ", BT1058 " + btHex + "\n");
    i2s_journal::step("ricerca dispositivi Bluetooth");
    out.push_back({"Dispositivi Bluetooth vicini (solo informativo)", LineResult::Skip,
                   espInquiry(at) + bt1058Scan(at)});
    i2s_journal::step("linea 4");
    const bool byProfile = !has(was.mod);
    const bool source = byProfile ? setSourceByProfile(at, std::atoi(was.prof.c_str()))
                                  : setRole(at, "1");
    if (source) {
        lineDspToBt(at, espMac, bt, out);
    } else if (byProfile) {
        out.push_back({"4 DSP OUT0 -> BT1058 I2S in", LineResult::NotTestable,
                       "il BT1058 non accetta il ruolo sorgente con AT+PROFILE (risposte esatte "
                       "nel registro AT)"});
    } else {
        out.push_back({"4 DSP OUT0 -> BT1058 I2S in", LineResult::Fail, "BT1058 non va in modo source"});
    }
    i2s_journal::step("linea 5");
    // Sink: V2.1.0 by MODCFG=0; V2.1.2 by its own starting PROFILE (sink)
    // with the I2S output on.
    if (setSink(at, was) && at.command("AT+PAIR=1")) {
        lineBtToDsp(at, bt, espMac, out);
    } else {
        out.push_back({"5 BT1058 I2S out -> DSP IN1", LineResult::Fail, "BT1058 non va in modo sink"});
    }
    (void)esp_bt_gap_remove_bond_device(bt);
    at.note("abbinamenti rimasti sull'ESP32: " + std::to_string(esp_bt_gap_get_bond_device_num())
            + "\n");
    btDown();
    i2s_journal::step("ripristino BT1058");
    if (restore(at, was, espMac)) {
        clearStart();
    }
    // The AT transcript goes with the last BT line, for whoever reads a FAIL.
    out.back().detail += "\nregistro AT del BT1058:\n" + at.log();
}

// -------------------------------------------------------------- scan

/** ESP32 Classic inquiry; no connection, no pairing. */
[[nodiscard]] std::string espInquiry(Bt1058At& log)
{
    {
        const std::lock_guard<std::mutex> lock(gSeenLock);
        gSeen.clear();
    }
    xEventGroupClearBits(gEvents, kInquiryDone);
    if (esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, kInquiryUnits, 0) != ESP_OK) {
        return "ricerca ESP32: non parte\n" + log.log();
    }
    (void)waitBits(kInquiryDone, kInquiryWaitMs);
    (void)esp_bt_gap_cancel_discovery();
    const std::lock_guard<std::mutex> lock(gSeenLock);
    std::string text = "ricerca ESP32 (Bluetooth classico): " + std::to_string(gSeen.size())
                       + " dispositivi\n";
    for (const auto& d : gSeen) {
        char line[160];
        std::snprintf(line, sizeof(line), "  %s  %-28s  RSSI %4d dBm  classe 0x%06lx\n",
                      d.mac.c_str(), d.name.empty() ? "(senza nome)" : d.name.c_str(), d.rssi,
                      static_cast<unsigned long>(d.cod));
        text += line;
    }
    return text;
}

/** BT1058 AT+SCAN: the raw +SCAN lines (format of the module). */
[[nodiscard]] std::string bt1058Scan(Bt1058At& at)
{
    std::string rx = at.collect("AT+SCAN=1", "+SCAN=E", kBtScanMs);
    if (rx.find("ERR") != std::string::npos) {
        rx = at.collect("AT+SCAN", "+SCAN=E", kBtScanMs);
    }
    std::string text = "ricerca BT1058 (AT+SCAN):\n";
    std::size_t pos = 0;
    int n = 0;
    while ((pos = rx.find("+SCAN=", pos)) != std::string::npos) {
        const auto end = rx.find_first_of("\r\n", pos);
        const std::string line = rx.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        if (line != "+SCAN=E") {
            text += "  " + line + "\n";
            ++n;
        }
        pos += 6;
    }
    text += "  " + std::to_string(n) + " righe\n";
    return text;
}

// -------------------------------------------------------------- line 6

// ADAU1452 Rev D registers (2-ricerca.md R4).
constexpr std::uint16_t kRegPowerEnable1 = 0xF051U;  ///< bit 2 TX_PWR (p.118)
constexpr std::uint16_t kTxPwrBit = 1U << 2;
constexpr std::uint16_t kRegSpdifTxInput = 0xF1C0U;  ///< 01 = from the DSP (p.123)
constexpr std::uint16_t kRegSpdifTxEn = 0xF690U;     ///< 1 = enabled (p.167)
constexpr int kVuLineL = 8;
constexpr int kVuLineR = 9;

/**
 * The S/PDIF output has no way back (SPDIFIN, pad 4, not connected; the
 * PLT237 has no status pin, and J5 is not fitted yet): only what the DSP
 * side shows is checked.
 */
void lineToslink(std::vector<LineVerdict>& out)
{
    auto& dsp = board_v2::dsp();
    const auto pwr = dsp.readRegister(kRegPowerEnable1);
    const auto src = dsp.readRegister(kRegSpdifTxInput);
    const auto en = dsp.readRegister(kRegSpdifTxEn);
    (void)dsp.setTestSignal(adau1452::TestSignal::Tone);
    vTaskDelay(pdMS_TO_TICKS(kSettleMs));
    const auto vu = dsp.readVu();
    const bool regsOk = pwr && src && en && (*pwr & kTxPwrBit) != 0U
                        && (*src & 0x3U) == 1U && (*en & 1U) == 1U;
    const bool feedOk = vu && (*vu)[kVuLineL] > kOnDb && (*vu)[kVuLineR] > kOnDb;
    char d[220];
    std::snprintf(d, sizeof(d),
                  "POWER_ENABLE1 0x%04x (TX_PWR %s), SPDIFTX_INPUT 0x%04x (1 = DSP), "
                  "SPDIF_TX_EN 0x%04x; tono DSP verso la linea: VU L %.0f R %.0f dB\n",
                  pwr ? *pwr : 0xFFFFU, pwr && (*pwr & kTxPwrBit) != 0U ? "acceso" : "SPENTO",
                  src ? *src : 0xFFFFU, en ? *en : 0xFFFFU,
                  vu ? (*vu)[kVuLineL] : -200.0F, vu ? (*vu)[kVuLineR] : -200.0F);
    std::string detail = d;
    // J5 (PLT237) is not fitted yet on the v2 boards (Michele, 22/12): no
    // blinking, only the DSP side.
    (void)dsp.setTestSignal(adau1452::TestSignal::Off);
    detail += regsOk && feedOk ? "lato DSP giusto; luce non provabile: J5 non montato"
                               : "lato DSP NON pronto: il TOSLINK non può trasmettere";
    out.push_back({"6 DSP SPDIFOUT -> TOSLINK J5",
                   regsOk && feedOk ? LineResult::NotTestable : LineResult::Fail, detail});
}

} // namespace

std::string restoreBt1058()
{
    Bt1058At at;
    if (!at.powerUp()) {
        return "il BT1058 non risponde agli AT\n" + at.log();
    }
    BtSettings left;
    if (!loadStart(left)) {
        return "nessun valore salvato: niente da rimettere\n";
    }
    const bool ok = restorePending(at);
    return std::string(ok ? "BT1058 rimesso come prima della prova\n"
                          : "ripristino NON riuscito, valori lasciati in NVS\n")
           + at.log();
}

const char* btSettingsFound()
{
    return gFound;
}

std::string scanNearby(bool viaBt1058)
{
    Bt1058At at;
    std::string text;
    if (btUp(at)) {
        text += espInquiry(at);
        btDown();
    } else {
        text += at.log();
    }
    if (viaBt1058) {
        text += at.powerUp() ? bt1058Scan(at) : "BT1058 non risponde agli AT\n";
    }
    return text;
}

void phoneToDsp(std::vector<LineVerdict>& out, int seconds)
{
    phoneLine(out, seconds);
}

bool isSpeakerMac(const std::string& mac)
{
    return !speakerMac(mac).empty();
}

void dspToSpeaker(std::vector<LineVerdict>& out, const std::string& mac)
{
    speakerLine(out, mac);
}

void chooseSourceProfile(int profile)
{
    gChosenProfile = profile;
}

void lineBtAndToslink(std::vector<LineVerdict>& out)
{
    btLines(out);
    i2s_journal::step("linea 6 TOSLINK");
    lineToslink(out);
}

} // namespace i2s_line_test

#endif // CONFIG_DIGIRADIO_I2S_TEST
