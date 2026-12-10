/**
 * @file    DspFeatures.cpp
 * @brief   DspFeatures implementation.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */

#include "core/DspFeatures.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace core {

namespace {

/** Position just after `"key":` and its spaces, or npos. */
[[nodiscard]] std::size_t valueAt(std::string_view json, std::string_view key)
{
    const std::string needle = "\"" + std::string(key) + "\":";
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

/** nullopt when absent; false in `ok` when malformed or outside lo..hi. */
[[nodiscard]] std::optional<float> readNumber(std::string_view json,
                                              std::string_view key, float lo,
                                              float hi, bool& ok)
{
    const std::size_t at = valueAt(json, key);
    if (at == std::string_view::npos) {
        return std::nullopt;
    }
    const std::string text(json.substr(at, 24U));
    char* end = nullptr;
    const float value = std::strtof(text.c_str(), &end);
    if (end == text.c_str() || !std::isfinite(value) || value < lo
        || value > hi) {
        ok = false;
        return std::nullopt;
    }
    return value;
}

[[nodiscard]] std::optional<bool> readBool(std::string_view json,
                                           std::string_view key, bool& ok)
{
    const std::size_t at = valueAt(json, key);
    if (at == std::string_view::npos) {
        return std::nullopt;
    }
    if (json.substr(at, 4U) == "true") {
        return true;
    }
    if (json.substr(at, 5U) != "false") {
        ok = false;
    }
    return false;
}

[[nodiscard]] std::optional<DspTestSignal> readTest(std::string_view json,
                                                    bool& ok)
{
    const std::size_t at = valueAt(json, "test");
    if (at == std::string_view::npos) {
        return std::nullopt;
    }
    if (json.substr(at, 5U) == "\"off\"") {
        return DspTestSignal::Off;
    }
    if (json.substr(at, 6U) == "\"tone\"") {
        return DspTestSignal::Tone;
    }
    ok = false;
    return std::nullopt;
}

void readSettings(std::string_view json, DspFeatureSettings& s, bool& ok)
{
    s.nightMode = readBool(json, "night_mode", ok).value_or(s.nightMode);
    s.adaptive = readBool(json, "adaptive", ok).value_or(s.adaptive);
    s.adaptiveStrength = readNumber(json, "adaptive_strength", 0.0F, 1.0F, ok)
                             .value_or(s.adaptiveStrength);
    s.test = readTest(json, ok).value_or(s.test);
    s.testHz = readNumber(json, "test_hz", kMinTestHz, kMaxTestHz, ok)
                   .value_or(s.testHz);
}

void append(std::string& out, const char* key, float value)
{
    std::array<char, 48> text{};
    std::snprintf(text.data(), text.size(), "\"%s\":%.2f,", key,
                  static_cast<double>(value));
    out += text.data();
}

void append(std::string& out, const char* key, bool value)
{
    out += std::string("\"") + key + "\":" + (value ? "true," : "false,");
}

} // namespace

std::expected<DspFeatureUpdate, ParseError> parseDspFeaturesJson(
    std::string_view body, const DspFeatureSettings& base)
{
    if (body.find('{') == std::string_view::npos) {
        return std::unexpected(ParseError::InvalidJson);
    }
    bool ok = true;
    DspFeatureUpdate update{.settings = base,
                            .width = std::nullopt,
                            .bassEnhancer = std::nullopt,
                            .bassIntensity = std::nullopt};
    readSettings(body, update.settings, ok);
    update.width = readNumber(body, "width", 0.0F, 1.0F, ok);
    update.bassEnhancer = readBool(body, "bass_enhancer", ok);
    update.bassIntensity = readNumber(body, "bass_intensity", 0.0F, 1.0F, ok);
    if (!ok) {
        return std::unexpected(ParseError::InvalidJson);
    }
    return update;
}

std::string serializeDspFeaturesJson(const DspFeatureView& view)
{
    const DspFeatureSettings& s = view.settings;
    std::string out = "{";
    append(out, "width", view.width);
    append(out, "night_mode", s.nightMode);
    append(out, "bass_enhancer", view.bassEnhancer);
    append(out, "bass_intensity", view.bassIntensity);
    append(out, "adaptive", s.adaptive);
    append(out, "adaptive_strength", s.adaptiveStrength);
    append(out, "adaptive_available", view.adaptiveAvailable);
    append(out, "test_hz", s.testHz);
    out += std::string(R"("test":")")
           + (s.test == DspTestSignal::Tone ? "tone" : "off") + "\"}";
    return out;
}

std::optional<std::array<float, kCompressorPoints>> nightCompressorCurve(
    std::span<const float> compiled, std::size_t shift)
{
    if (compiled.size() != kCompressorPoints) {
        return std::nullopt;
    }
    for (const float gain : compiled) {
        if (!(gain > 0.0F)) {
            return std::nullopt;
        }
    }
    const std::size_t last = kCompressorPoints - 1U;
    const float lastDb = 20.0F * std::log10(compiled[last]);
    const float slopeDb = lastDb - 20.0F * std::log10(compiled[last - 1U]);
    std::array<float, kCompressorPoints> out{};
    for (std::size_t i = 0U; i < kCompressorPoints; ++i) {
        const std::size_t from = i + shift;
        out[i] = from <= last
                     ? compiled[from]
                     : std::pow(10.0F,
                                (lastDb + slopeDb * static_cast<float>(
                                              from - last))
                                    / 20.0F);
    }
    return out;
}

float beepFrequencyParam(float hz) noexcept
{
    const float clamped =
        hz < kMinTestHz ? kMinTestHz : (hz > kMaxTestHz ? kMaxTestHz : hz);
    return kBeepFreqParamAt440Hz * clamped / 440.0F;
}

} // namespace core
