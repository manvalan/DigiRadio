/**
 * @file    DspFeatures.hpp
 * @brief   v1 DSP features that cost no DSP instructions: settings, JSON
 *          of /api/dsp/features, night compressor curve, test tone.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * The keys follow the v2 firmware's /api/dsp/features, so one app screen
 * serves both boards; v1 answers only the keys its ADAU1701 program can do.
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */
#pragma once

#include "core/ParseError.hpp"

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace core {

/** Speaker test signal in place of the programme. */
enum class DspTestSignal {
    Off,  ///< Programme plays.
    Tone, ///< Sine from Beep1 at DspFeatureSettings::testHz.
};

/** Feature settings kept by the firmware (not part of the audio profile). */
struct DspFeatureSettings {
    bool nightMode{false};       ///< Notte EQ + compressor 12 dB lower.
    bool adaptive{false};        ///< Adaptive sound (needs analysis bands).
    float adaptiveStrength{0.5F}; ///< 0..1, how far adaptive sound moves EQ.
    DspTestSignal test{DspTestSignal::Off}; ///< Never stored: off at boot.
    float testHz{1000.0F};       ///< Test tone frequency, 20..20000 Hz.
};

/** A PUT body: the settings, plus profile-backed keys when present. */
struct DspFeatureUpdate {
    DspFeatureSettings settings;       ///< Base settings with the body applied.
    std::optional<float> width;        ///< Stereo width 0..1 (SPhat1 spread).
    std::optional<bool> bassEnhancer;  ///< Bass Boost1 on/off.
    std::optional<float> bassIntensity; ///< Bass Boost1 intensity 0..1.
};

/** What GET /api/dsp/features reports. */
struct DspFeatureView {
    DspFeatureSettings settings; ///< Stored settings.
    float width{0.0F};           ///< From the audio profile, 0..1.
    bool bassEnhancer{false};    ///< Bass Boost1 level above 0.
    float bassIntensity{0.0F};   ///< Level used when the enhancer is on.
    bool adaptiveAvailable{false}; ///< DSP program has the analysis bands.
};

/** Points of the ADAU1701 RMS compressor gain table (COMPRESSOR1_0..33). */
inline constexpr std::size_t kCompressorPoints = 34U;

/** Night mode moves the compressor curve this many 3 dB points down. */
inline constexpr std::size_t kNightCompressorShift = 4U;

/** Lowest test tone, Hz. */
inline constexpr float kMinTestHz = 20.0F;

/** Highest test tone, Hz. */
inline constexpr float kMaxTestHz = 20000.0F;

/** Beep1 frequency parameter compiled for 440 Hz (DigiRadioFinale-v2.params,
 *  beep_freqBeepAlg1, cell description "Frequency[ 440 ]"). */
inline constexpr float kBeepFreqParamAt440Hz = 0.00331640243530273F;

/**
 * @brief    parseDspFeaturesJson — apply a PUT /api/dsp/features body.
 *
 * @dname    parseDspFeaturesJson
 * @param    body  JSON object with any subset of the keys.
 * @param    base  Current settings; absent keys keep their value.
 * @return   The update, or ParseError for a malformed or out-of-range key.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] std::expected<DspFeatureUpdate, ParseError> parseDspFeaturesJson(
    std::string_view body, const DspFeatureSettings& base);

/**
 * @brief    serializeDspFeaturesJson — body of GET /api/dsp/features.
 *
 * @dname    serializeDspFeaturesJson
 * @param    view  Settings plus the profile-backed values.
 * @return   JSON object.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] std::string serializeDspFeaturesJson(const DspFeatureView& view);

/**
 * @brief    nightCompressorCurve — compiled curve with a lower threshold.
 *
 * The table holds the gain applied at input levels 3 dB apart. Reading it
 * `shift` points further along moves every knee `3 × shift` dB lower with
 * the same ratios; past the end the last segment's slope continues.
 *
 * @dname    nightCompressorCurve
 * @param    compiled  The compiled gains, kCompressorPoints of them.
 * @param    shift     Points to move (kNightCompressorShift for night).
 * @return   The new gains, or nullopt if `compiled` has the wrong size or
 *           a gain that is not positive.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] std::optional<std::array<float, kCompressorPoints>>
nightCompressorCurve(std::span<const float> compiled, std::size_t shift);

/**
 * @brief    beepFrequencyParam — Beep1 frequency parameter for a tone.
 *
 * Linear in frequency, scaled from the value SigmaStudio compiled for
 * 440 Hz; the input is clamped to kMinTestHz..kMaxTestHz.
 *
 * @dname    beepFrequencyParam
 * @param    hz  Tone frequency.
 * @return   Value for BEEP1_BEEP_FREQ (5.23).
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] float beepFrequencyParam(float hz) noexcept;

} // namespace core
