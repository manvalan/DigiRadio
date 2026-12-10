/**
 * @file    dsp_features_test.cpp
 * @brief   Host tests for the v1 DSP features: JSON, night curve, tone.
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

#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

[[nodiscard]] bool expect(bool ok, const char* what)
{
    if (!ok) {
        std::cerr << "FAILED: " << what << '\n';
    }
    return ok;
}

[[nodiscard]] bool parseSubsetTest()
{
    core::DspFeatureSettings base;
    base.adaptiveStrength = 0.3F;
    const auto parsed = core::parseDspFeaturesJson(
        R"({"night_mode": true, "width":0.5, "test":"tone","test_hz":250})",
        base);
    return expect(parsed.has_value(), "subset parses")
           && expect(parsed->settings.nightMode, "night on")
           && expect(parsed->settings.adaptiveStrength == 0.3F, "kept")
           && expect(parsed->settings.test == core::DspTestSignal::Tone, "tone")
           && expect(parsed->settings.testHz == 250.0F, "hz")
           && expect(parsed->width && *parsed->width == 0.5F, "width")
           && expect(!parsed->bassEnhancer && !parsed->bassIntensity,
                     "absent profile keys");
}

[[nodiscard]] bool parseRejectsTest()
{
    const core::DspFeatureSettings base;
    return expect(!core::parseDspFeaturesJson("night", base), "not json")
           && expect(!core::parseDspFeaturesJson(R"({"width":1.5})", base),
                     "width range")
           && expect(!core::parseDspFeaturesJson(R"({"test":"pink"})", base),
                     "no pink noise on v1")
           && expect(!core::parseDspFeaturesJson(R"({"adaptive":1})", base),
                     "bool")
           && expect(!core::parseDspFeaturesJson(R"({"test_hz":5})", base),
                     "hz range");
}

[[nodiscard]] bool serializeTest()
{
    core::DspFeatureView view;
    view.settings.nightMode = true;
    view.width = 0.25F;
    const std::string json = core::serializeDspFeaturesJson(view);
    return expect(json.find(R"("night_mode":true)") != std::string::npos,
                  "night")
           && expect(json.find(R"("width":0.25)") != std::string::npos,
                     "width")
           && expect(json.find(R"("adaptive_available":false)")
                         != std::string::npos,
                     "adaptive unavailable")
           && expect(json.ends_with(R"("test":"off"})"), "test last");
}

[[nodiscard]] bool nightCurveTest()
{
    std::array<float, core::kCompressorPoints> compiled{};
    for (std::size_t i = 0U; i < compiled.size(); ++i) {
        // Flat to point 25, then −2 dB per point.
        const float db = i < 25U ? 0.0F : -2.0F * static_cast<float>(i - 24U);
        compiled[i] = std::pow(10.0F, db / 20.0F);
    }
    const auto night = core::nightCompressorCurve(compiled, 4U);
    const float kneeDb = 20.0F * std::log10((*night)[21]);
    const float endDb = 20.0F * std::log10((*night)[33]);
    return expect(night.has_value(), "curve")
           && expect((*night)[20] == 1.0F, "flat below the new knee")
           && expect(std::fabs(kneeDb + 2.0F) < 0.01F, "knee 4 points lower")
           && expect(std::fabs(endDb + 26.0F) < 0.01F, "slope continues")
           && expect(!core::nightCompressorCurve(
                         std::span<const float>(compiled).first(10U), 4U),
                     "size checked");
}

[[nodiscard]] bool beepTest()
{
    return expect(std::fabs(core::beepFrequencyParam(440.0F)
                            - core::kBeepFreqParamAt440Hz)
                      < 1e-9F,
                  "440 Hz is the compiled value")
           && expect(std::fabs(core::beepFrequencyParam(880.0F)
                               - 2.0F * core::kBeepFreqParamAt440Hz)
                         < 1e-9F,
                     "linear")
           && expect(core::beepFrequencyParam(1.0F)
                         == core::beepFrequencyParam(core::kMinTestHz),
                     "clamped");
}

} // namespace

int main()
{
    const bool ok = parseSubsetTest() && parseRejectsTest() && serializeTest()
                    && nightCurveTest() && beepTest();
    if (!ok) {
        return EXIT_FAILURE;
    }
    std::cout << "dsp_features_test: all passed\n";
    return EXIT_SUCCESS;
}
