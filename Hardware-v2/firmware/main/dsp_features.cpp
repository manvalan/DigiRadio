/**
 * @file    dsp_features.cpp
 * @brief   dsp_features implementation.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * JSON of GET/PUT /api/dsp/features (PUT takes any subset of the keys):
 *   balance −1..1, width 0..1.5, mono, loudness, night_mode, bass_enhancer,
 *   bass_intensity 0..2, duck_db −40..0, toslink_delay_ms 0..150,
 *   adaptive, adaptive_strength 0..1, autolevel_max_gain_db 0..18,
 *   trim_radio_db / trim_bt_db / trim_esp32_db −24..12,
 *   eq6_gain_db .. eq9_gain_db, eq6_hz .. eq9_hz, eq6_q .. eq9_q,
 *   test "off" | "tone" | "pink".
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */

#include "dsp_features.hpp"

#include "alarm_clock.hpp"
#include "net/SetupWebServer.hpp"
#include "system_diag.hpp"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>

namespace dsp_features {

namespace {

constexpr char kTag[] = "dsp_features";
constexpr char kNvsNamespace[] = "dspfeat";
constexpr char kNvsKey[] = "settings";
/** Bump when FeatureSettings changes layout: old blobs are then ignored. */
constexpr std::uint32_t kLayoutVersion = 1U;
constexpr int kTickMs = 100;
constexpr int kTicksPerSecond = 1000 / kTickMs;
/** Sleep timer: the volume fades out over the last minute, down to −40 dB
 *  relative, so the radio is nearly silent when it goes to standby. */
constexpr std::uint32_t kSleepFadeSeconds = 60U;
constexpr float kSleepFadeDepthDb = 40.0F;
constexpr std::array<const char*, 3> kTestNames = {"off", "tone", "pink"};
constexpr std::array<const char*, 3> kTrimKeys = {
    "trim_radio_db", "trim_bt_db", "trim_esp32_db"};

adau1452::Adau1452Dsp* gDsp = nullptr;

struct StoredSettings {
    std::uint32_t version;
    adau1452::FeatureSettings settings;
};

[[nodiscard]] std::optional<adau1452::FeatureSettings> loadSettings()
{
    nvs_handle_t handle = 0;
    if (nvs_open(kNvsNamespace, NVS_READONLY, &handle) != ESP_OK) {
        return std::nullopt;
    }
    StoredSettings stored = {};
    std::size_t size = sizeof(stored);
    const esp_err_t err = nvs_get_blob(handle, kNvsKey, &stored, &size);
    nvs_close(handle);
    if (err != ESP_OK || size != sizeof(stored)
        || stored.version != kLayoutVersion) {
        return std::nullopt;
    }
    return stored.settings;
}

void saveSettings(const adau1452::FeatureSettings& settings)
{
    nvs_handle_t handle = 0;
    if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) != ESP_OK) {
        ESP_LOGW(kTag, "settings not saved: NVS open failed");
        return;
    }
    const StoredSettings stored = {kLayoutVersion, settings};
    if (nvs_set_blob(handle, kNvsKey, &stored, sizeof(stored)) != ESP_OK
        || nvs_commit(handle) != ESP_OK) {
        ESP_LOGW(kTag, "settings not saved");
    }
    nvs_close(handle);
}

/** Position just after `"key":` and its spaces, or npos. */
[[nodiscard]] std::size_t valueAt(std::string_view json, const char* key)
{
    const std::string needle = std::string("\"") + key + "\":";
    std::size_t at = json.find(needle);
    if (at == std::string_view::npos) {
        return at;
    }
    at += needle.size();
    while (at < json.size() && (json[at] == ' ' || json[at] == '\t')) {
        ++at;
    }
    return at < json.size() ? at : std::string_view::npos;
}

/** Leaves value as it is when the key is absent; false if malformed. */
[[nodiscard]] bool readNumber(std::string_view json, const char* key,
                              float& value)
{
    const std::size_t at = valueAt(json, key);
    if (at == std::string_view::npos) {
        return true;
    }
    const std::string text(json.substr(at, 24U));
    char* end = nullptr;
    const float parsed = std::strtof(text.c_str(), &end);
    if (end == text.c_str()) {
        return false;
    }
    value = parsed;
    return true;
}

[[nodiscard]] bool readBool(std::string_view json, const char* key,
                            bool& value)
{
    const std::size_t at = valueAt(json, key);
    if (at == std::string_view::npos) {
        return true;
    }
    if (json.substr(at, 4U) == "true") {
        value = true;
        return true;
    }
    if (json.substr(at, 5U) == "false") {
        value = false;
        return true;
    }
    return false;
}

[[nodiscard]] bool readTest(std::string_view json,
                            adau1452::TestSignal& value)
{
    const std::size_t at = valueAt(json, "test");
    if (at == std::string_view::npos) {
        return true;
    }
    for (std::size_t i = 0U; i < kTestNames.size(); ++i) {
        const std::string quoted = std::string("\"") + kTestNames[i] + "\"";
        if (json.substr(at, quoted.size()) == quoted) {
            value = static_cast<adau1452::TestSignal>(i);
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool readFlags(std::string_view json,
                             adau1452::FeatureSettings& s)
{
    return readBool(json, "mono", s.mono)
           && readBool(json, "loudness", s.loudness)
           && readBool(json, "night_mode", s.nightMode)
           && readBool(json, "bass_enhancer", s.bassEnhancer)
           && readBool(json, "adaptive", s.adaptive)
           && readTest(json, s.test);
}

[[nodiscard]] bool readLevels(std::string_view json,
                              adau1452::FeatureSettings& s)
{
    float delay = static_cast<float>(s.toslinkDelayMs);
    const bool ok = readNumber(json, "balance", s.balance)
                    && readNumber(json, "width", s.width)
                    && readNumber(json, "bass_intensity", s.bassIntensity)
                    && readNumber(json, "duck_db", s.duckDb)
                    && readNumber(json, "toslink_delay_ms", delay)
                    && readNumber(json, "adaptive_strength",
                                  s.adaptiveStrength)
                    && readNumber(json, "autolevel_max_gain_db",
                                  s.autoLevelMaxGainDb);
    s.toslinkDelayMs = delay < 0.0F ? 0U : static_cast<unsigned>(delay);
    return ok;
}

[[nodiscard]] bool readBands(std::string_view json,
                             adau1452::FeatureSettings& s)
{
    for (std::size_t i = 0U; i < s.trimDb.size(); ++i) {
        if (!readNumber(json, kTrimKeys[i], s.trimDb[i])) {
            return false;
        }
    }
    for (std::size_t i = 0U; i < s.extraEq.size(); ++i) {
        const std::string stage = "eq" + std::to_string(i + 6U);
        adau1452::ExtraEqBand& band = s.extraEq[i];
        if (!readNumber(json, (stage + "_gain_db").c_str(), band.gainDb)
            || !readNumber(json, (stage + "_hz").c_str(), band.centerHz)
            || !readNumber(json, (stage + "_q").c_str(), band.q)) {
            return false;
        }
    }
    return true;
}

void append(std::string& out, const char* key, float value)
{
    std::array<char, 48> text = {};
    std::snprintf(text.data(), text.size(), "\"%s\":%.2f,", key,
                  static_cast<double>(value));
    out += text.data();
}

void append(std::string& out, const char* key, bool value)
{
    out += std::string("\"") + key + "\":" + (value ? "true," : "false,");
}

[[nodiscard]] const char* contentName(adau1452::Content content)
{
    switch (content) {
    case adau1452::Content::Speech:
        return "speech";
    case adau1452::Content::Music:
        return "music";
    default:
        return "unknown";
    }
}

void appendBands(std::string& out, const adau1452::FeatureSettings& s)
{
    for (std::size_t i = 0U; i < s.trimDb.size(); ++i) {
        append(out, kTrimKeys[i], s.trimDb[i]);
    }
    for (std::size_t i = 0U; i < s.extraEq.size(); ++i) {
        const std::string stage = "eq" + std::to_string(i + 6U);
        append(out, (stage + "_gain_db").c_str(), s.extraEq[i].gainDb);
        append(out, (stage + "_hz").c_str(), s.extraEq[i].centerHz);
        append(out, (stage + "_q").c_str(), s.extraEq[i].q);
    }
}

void appendAdaptive(std::string& out)
{
    const adau1452::AdaptiveStatus status = gDsp->adaptiveStatus();
    out += std::string(R"("adaptive_content":")")
           + contentName(status.content) + R"(","adaptive_gains_db":[)";
    for (std::size_t i = 0U; i < status.gainsDb.size(); ++i) {
        std::array<char, 16> text = {};
        std::snprintf(text.data(), text.size(), i == 0U ? "%.2f" : ",%.2f",
                      static_cast<double>(status.gainsDb[i]));
        out += text.data();
    }
    out += "],";
}

std::string featuresJson()
{
    const adau1452::FeatureSettings s = gDsp->features();
    std::string out = "{";
    append(out, "balance", s.balance);
    append(out, "width", s.width);
    append(out, "mono", s.mono);
    append(out, "loudness", s.loudness);
    append(out, "night_mode", s.nightMode);
    append(out, "bass_enhancer", s.bassEnhancer);
    append(out, "bass_intensity", s.bassIntensity);
    append(out, "duck_db", s.duckDb);
    append(out, "toslink_delay_ms", static_cast<float>(s.toslinkDelayMs));
    append(out, "adaptive", s.adaptive);
    append(out, "adaptive_strength", s.adaptiveStrength);
    append(out, "autolevel_max_gain_db", s.autoLevelMaxGainDb);
    appendBands(out, s);
    appendAdaptive(out);
    append(out, "foreign_program", gDsp->foreignProgram());
    out += std::string(R"("test":")")
           + kTestNames[static_cast<std::size_t>(s.test)] + "\"}";
    return out;
}

std::optional<std::string> setFeatures(std::string_view body)
{
    if (body.find('{') == std::string_view::npos) {
        return std::nullopt;
    }
    adau1452::FeatureSettings s = gDsp->features();
    if (!readFlags(body, s) || !readLevels(body, s) || !readBands(body, s)) {
        return std::nullopt;
    }
    if (!gDsp->setFeatures(s)) {
        ESP_LOGW(kTag, "settings stored, DSP not updated");
    }
    saveSettings(gDsp->features());
    return featuresJson();
}

void appendPair(std::string& out, const char* key,
                const adau1452::VuLevels& vu, std::size_t at)
{
    std::array<char, 64> text = {};
    std::snprintf(text.data(), text.size(), "\"%s\":[%.1f,%.1f],", key,
                  static_cast<double>(vu[at]),
                  static_cast<double>(vu[at + 1U]));
    out += text.data();
}

std::string vuJson()
{
    const auto vu = gDsp->readVu();
    const auto bands = gDsp->readBands();
    if (!vu || !bands) {
        return R"({"error":"dsp_unavailable"})";
    }
    std::string out = "{";
    appendPair(out, "radio", *vu, 0U);
    appendPair(out, "bt", *vu, 2U);
    appendPair(out, "esp32", *vu, 4U);
    appendPair(out, "out_bt", *vu, 6U);
    appendPair(out, "out_line", *vu, 8U);
    std::array<char, 96> text = {};
    const auto& b = *bands;
    std::snprintf(text.data(), text.size(),
                  "\"bands\":[%.1f,%.1f,%.1f,%.1f,%.1f]}",
                  static_cast<double>(b[0]), static_cast<double>(b[1]),
                  static_cast<double>(b[2]), static_cast<double>(b[3]),
                  static_cast<double>(b[4]));
    return out + text.data();
}

[[nodiscard]] float sleepFadeDb()
{
    const std::uint32_t left = alarm_clock::sleepSecondsLeft();
    if (left == 0U || left >= kSleepFadeSeconds) {
        return 0.0F;
    }
    const float remaining =
        static_cast<float>(left) / static_cast<float>(kSleepFadeSeconds);
    return -kSleepFadeDepthDb * (1.0F - remaining);
}

void featuresTask(void* /*arg*/)
{
    TickType_t wake = xTaskGetTickCount();
    for (int tick = 0;; ++tick) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(kTickMs));
        // Errors here are expected before the DSP boots and while
        // SigmaStudio+ owns it: the next tick tries again.
        (void)gDsp->tick(static_cast<float>(kTickMs));
        if (tick % kTicksPerSecond == 0) {
            (void)gDsp->setFadeDb(sleepFadeDb());
        }
    }
}

} // namespace

bool start(adau1452::Adau1452Dsp& dsp)
{
    gDsp = &dsp;
    if (const auto stored = loadSettings()) {
        if (!dsp.setFeatures(*stored)) {
            ESP_LOGW(kTag, "stored settings not applied: DSP not ready");
        }
    }
    static const net::DspFeaturesApi api{
        .featuresJson = &featuresJson,
        .setFeatures = &setFeatures,
        .vuJson = &vuJson,
    };
    net::setDspFeaturesApi(&api);
    TaskHandle_t handle = nullptr;
    if (xTaskCreate(featuresTask, "dsp_features", 4096, nullptr, 3, &handle)
        != pdPASS) {
        return false;
    }
    system_diag::watchTask("dsp_features", handle);
    return true;
}

} // namespace dsp_features
