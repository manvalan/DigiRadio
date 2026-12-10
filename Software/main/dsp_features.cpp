/**
 * @file    dsp_features.cpp
 * @brief   dsp_features implementation (v1, ADAU1701).
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * JSON of GET/PUT /api/dsp/features (PUT takes any subset of the keys):
 *   width 0..1, night_mode, bass_enhancer, bass_intensity 0..1,
 *   adaptive, adaptive_strength 0..1, test "off" | "tone", test_hz.
 * GET also reports adaptive_available. The keys are those of the v2
 * firmware that the ADAU1701 program can do without new DSP blocks.
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */

#include "dsp_features.hpp"

#include "net/SetupWebServer.hpp"
#include "system_diag.hpp"

#include "DigiRadio_IC_1_PARAM.h"
#include "core/AudioPreset.hpp"
#include "core/DspFeatures.hpp"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <optional>
#include <span>
#include <string>

namespace dsp_features {

namespace {

constexpr char kTag[] = "dsp_features";
constexpr char kNvsNamespace[] = "dspfeat";
constexpr char kNvsKey[] = "v1";
/** Bump when StoredSettings changes layout: old blobs are then ignored. */
constexpr std::uint32_t kLayoutVersion = 1U;
constexpr TickType_t kTickPeriod = pdMS_TO_TICKS(1000);
/** Bass enhancer intensity when it is first switched on. */
constexpr float kDefaultBassIntensity = 0.6F;
/** Beep1 ENABLE is its output gain: 0.1 is −20 dB, a safe test level. */
constexpr float kTestToneGain = 0.1F;
/** "Notte" in core::factoryPresets(). */
constexpr std::size_t kNightPreset = 5U;

/**
 * Adaptive sound needs analysis bands (two 1×RTA on band-passed input)
 * that DigiRadioFinale-v2 does not have. When the SigmaStudio export with
 * them lands, set this to true, read them in adaptiveStep() and move the
 * PEQ there; the settings, the API and the task are already in place.
 */
constexpr bool kAdaptiveBandsInProgram = false;

/** Compressor1 gain table as compiled (DigiRadio_IC_1_PARAM.h,
 *  DigiRadioFinale-v2 export of 2026-10-27, COMPRESSOR1_0..33). */
constexpr std::array<float, core::kCompressorPoints> kCompiledCompressor = {
    1.00311601888888F, 1.00311601888888F, 1.02590938158687F,
    1.04922066780847F, 1.07306164610137F, 1.09744435242479F,
    1.12238109622576F, 1.14788446665343F, 1.17396733891461F,
    1.20064288077378F, 1.22792455920072F, 1.24653099427636F,
    1.23238492227159F, 1.21839938486571F, 1.20457256025564F,
    1.19090264731277F, 1.17738786534834F, 1.16402645388145F,
    1.15597693673112F, 1.15523748399895F, 1.15449850427823F,
    1.15375999726641F, 1.1530219626611F,  1.1522844001601F,
    1.15154730946143F, 0.957186942046757F, 0.76491554159533F,
    0.611265950330417F, 0.488480154624733F, 0.390358503255779F,
    0.311946677099206F, 0.249285537631736F, 0.199211223694428F,
    0.159195403082137F,
};

struct StoredSettings {
    std::uint32_t version;
    core::DspFeatureSettings settings;
    float bassMemory;
};

audio::AudioService* gAudio = nullptr;
core::IDsp* gDsp = nullptr;
std::mutex gMutex; // guards everything below
core::DspFeatureSettings gSettings;
float gBassMemory = kDefaultBassIntensity;
/** Profile EQ the night EQ last replaced; a change means re-assert. */
std::optional<core::EqProfile> gDayEq;

void loadSettings()
{
    nvs_handle_t handle = 0;
    if (nvs_open(kNvsNamespace, NVS_READONLY, &handle) != ESP_OK) {
        return;
    }
    StoredSettings stored = {};
    std::size_t size = sizeof(stored);
    const esp_err_t err = nvs_get_blob(handle, kNvsKey, &stored, &size);
    nvs_close(handle);
    if (err != ESP_OK || size != sizeof(stored)
        || stored.version != kLayoutVersion) {
        return;
    }
    gSettings = stored.settings;
    gSettings.test = core::DspTestSignal::Off; // never resumed at boot
    gBassMemory = stored.bassMemory;
}

void saveSettings()
{
    nvs_handle_t handle = 0;
    if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) != ESP_OK) {
        ESP_LOGW(kTag, "settings not saved: NVS open failed");
        return;
    }
    const StoredSettings stored = {kLayoutVersion, gSettings, gBassMemory};
    if (nvs_set_blob(handle, kNvsKey, &stored, sizeof(stored)) != ESP_OK
        || nvs_commit(handle) != ESP_OK) {
        ESP_LOGW(kTag, "settings not saved");
    }
    nvs_close(handle);
}

// ---- Night mode -----------------------------------------------------------

[[nodiscard]] bool sameEq(const core::EqProfile& a, const core::EqProfile& b)
{
    for (std::uint8_t i = 0U; i < core::EqBandIndex::kBandCount; ++i) {
        const auto index = *core::EqBandIndex::tryFromIndex(i);
        const core::EqBandSettings& x = a.band(index);
        const core::EqBandSettings& y = b.band(index);
        if (x.gain.value() != y.gain.value()
            || x.center.value() != y.center.value() || x.q != y.q) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool writeCompressor(std::span<const float> gains)
{
    for (std::size_t i = 0U; i < gains.size(); ++i) {
        const auto address =
            static_cast<unsigned>(ADDR_COMPRESSOR1_0 + static_cast<int>(i));
        if (!gDsp->writeRawParam(address, gains[i])) {
            return false;
        }
    }
    return true;
}

/** Night on: Notte EQ straight to the DSP (the stored profile keeps the
 *  user's EQ) and the compressor 12 dB lower. Off: both back. */
[[nodiscard]] bool applyNight(bool on)
{
    const core::EqProfile& profileEq = gAudio->currentProfile().eq;
    if (!on) {
        gDayEq.reset();
        return gDsp->applyEq(profileEq) && writeCompressor(kCompiledCompressor);
    }
    const auto curve = core::nightCompressorCurve(
        kCompiledCompressor, core::kNightCompressorShift);
    gDayEq = profileEq;
    return curve
           && gDsp->applyEq(core::factoryPresets()[kNightPreset].eq)
           && writeCompressor(*curve);
}

/** A station recall or an EQ edit rewrites the PEQ: put the night EQ back. */
void keepNightEq()
{
    if (gSettings.nightMode && gDayEq
        && !sameEq(*gDayEq, gAudio->currentProfile().eq)) {
        gDayEq = gAudio->currentProfile().eq;
        if (!gDsp->applyEq(core::factoryPresets()[kNightPreset].eq)) {
            ESP_LOGW(kTag, "night EQ not restored");
        }
    }
}

// ---- Test tone ------------------------------------------------------------

[[nodiscard]] bool applyTest(const core::DspFeatureSettings& s)
{
    if (s.test == core::DspTestSignal::Off) {
        return gDsp->setBeepEnabled(false)
               && gDsp->selectSource(gAudio->currentProfile().activeSource);
    }
    return gDsp->writeRawParam(static_cast<unsigned>(ADDR_BEEP1_BEEP_FREQ),
                               core::beepFrequencyParam(s.testHz))
           && gDsp->writeRawParam(static_cast<unsigned>(ADDR_BEEP1_ENABLE),
                                  kTestToneGain)
           && gDsp->writeRawParam(static_cast<unsigned>(ADDR_BEEP1_KICK), 1.0F)
           && gDsp->selectSource(core::ActiveSource::Beep);
}

// ---- Profile-backed keys --------------------------------------------------

[[nodiscard]] core::EnhanceLevel levelOf(float fraction)
{
    const auto level = core::EnhanceLevel::tryFromLevel(
        static_cast<std::uint32_t>(std::lround(fraction * 100.0F)));
    return level ? *level : core::EnhanceLevel::zero();
}

[[nodiscard]] bool applyWidth(std::optional<float> width)
{
    return !width || gAudio->setStereoEnhance(levelOf(*width), true);
}

[[nodiscard]] bool applyBass(const core::DspFeatureUpdate& update)
{
    if (!update.bassEnhancer && !update.bassIntensity) {
        return true;
    }
    const float current = gAudio->currentProfile().enhancements.bass.fraction();
    if (current > 0.0F) {
        gBassMemory = current;
    }
    gBassMemory = update.bassIntensity.value_or(gBassMemory);
    const bool on = update.bassEnhancer.value_or(current > 0.0F);
    return static_cast<bool>(
        gAudio->setBassEnhance(levelOf(on ? gBassMemory : 0.0F), true));
}

// ---- Adaptive sound hook --------------------------------------------------

/** One step of adaptive sound; does nothing until the program has bands. */
void adaptiveStep()
{
    if (!kAdaptiveBandsInProgram || !gSettings.adaptive) {
        return;
    }
    // Read the analysis bands, classify speech/music and move the PEQ
    // toward the matching preset by gSettings.adaptiveStrength.
}

// ---- HTTP API -------------------------------------------------------------

std::string featuresJsonLocked()
{
    const core::AudioEnhancements& e = gAudio->currentProfile().enhancements;
    const float bass = e.bass.fraction();
    return core::serializeDspFeaturesJson(core::DspFeatureView{
        .settings = gSettings,
        .width = e.stereo.fraction(),
        .bassEnhancer = bass > 0.0F,
        .bassIntensity = bass > 0.0F ? bass : gBassMemory,
        .adaptiveAvailable = kAdaptiveBandsInProgram,
    });
}

std::string featuresJson()
{
    const std::lock_guard lock(gMutex);
    return featuresJsonLocked();
}

[[nodiscard]] bool testChanged(const core::DspFeatureSettings& next)
{
    return next.test != gSettings.test
           || (next.test == core::DspTestSignal::Tone
               && next.testHz != gSettings.testHz);
}

void applyUpdate(const core::DspFeatureUpdate& update)
{
    const core::DspFeatureSettings& next = update.settings;
    const bool nightOk =
        next.nightMode == gSettings.nightMode || applyNight(next.nightMode);
    const bool testOk = !testChanged(next) || applyTest(next);
    const bool ok = nightOk && testOk && applyWidth(update.width)
                    && applyBass(update);
    if (!ok) {
        ESP_LOGW(kTag, "settings stored, DSP not fully updated");
    }
}

std::optional<std::string> setFeatures(std::string_view body)
{
    const std::lock_guard lock(gMutex);
    const auto update = core::parseDspFeaturesJson(body, gSettings);
    if (!update) {
        return std::nullopt;
    }
    applyUpdate(*update);
    gSettings = update->settings;
    saveSettings();
    return featuresJsonLocked();
}

void appendPair(std::string& out, const char* key, float left, float right)
{
    std::array<char, 64> text = {};
    std::snprintf(text.data(), text.size(), "\"%s\":[%.1f,%.1f],", key,
                  static_cast<double>(left), static_cast<double>(right));
    out += text.data();
}

/** Same shape as the v2 /api/dsp/vu for the meters v1 has. */
std::string vuJson()
{
    const auto levels = gAudio->readLevels();
    if (!levels) {
        return R"({"error":"dsp_unavailable"})";
    }
    std::string out = "{";
    appendPair(out, "radio", levels->radioInLeftDb, levels->radioInRightDb);
    appendPair(out, "esp32", levels->bluetoothInLeftDb,
               levels->bluetoothInRightDb);
    appendPair(out, "out_bt", levels->outputLeftDb, levels->outputRightDb);
    out.back() = '}';
    return out;
}

void featuresTask(void* /*arg*/)
{
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&wake, kTickPeriod);
        const std::lock_guard lock(gMutex);
        keepNightEq();
        adaptiveStep();
    }
}

} // namespace

bool start(audio::AudioService& audio, core::IDsp& dsp)
{
    gAudio = &audio;
    gDsp = &dsp;
    {
        const std::lock_guard lock(gMutex);
        loadSettings();
        if (gSettings.nightMode && !applyNight(true)) {
            ESP_LOGW(kTag, "night mode not applied: DSP not ready");
        }
    }
    static const net::DspFeaturesApi api{
        .featuresJson = &featuresJson,
        .setFeatures = &setFeatures,
        .vuJson = &vuJson,
    };
    net::setDspFeaturesApi(&api);
    TaskHandle_t handle = nullptr;
    if (xTaskCreate(featuresTask, "dsp_features", 3072, nullptr, 2, &handle)
        != pdPASS) {
        return false;
    }
    system_diag::watchTask("dsp_features", handle);
    return true;
}

} // namespace dsp_features
