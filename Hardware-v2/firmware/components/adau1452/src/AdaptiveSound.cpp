/**
 * @file    AdaptiveSound.cpp
 * @brief   AdaptiveSound implementation (RBJ cookbook filters).
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */

#include "adau1452/AdaptiveSound.hpp"

#include <algorithm>
#include <cmath>

namespace adau1452 {

namespace {

constexpr float kPi = 3.14159265358979F;
constexpr float kSilenceDb = -60.0F;  ///< Below this nothing adapts.
constexpr float kMaxBoostDb = 6.0F;   ///< Limit of every correction.
constexpr float kSlewDbPerSec = 1.5F; ///< Slow enough not to be heard.
constexpr float kActiveDb = 0.05F;

[[nodiscard]] float clampf(float v, float lo, float hi) noexcept
{
    return std::min(std::max(v, lo), hi);
}

/** Normalise by a0 into the program's sign convention. */
[[nodiscard]] Biquad pack(float b0, float b1, float b2, float a0, float a1,
                          float a2) noexcept
{
    return {b0 / a0, b1 / a0, b2 / a0, -a1 / a0, -a2 / a0};
}

[[nodiscard]] float shelfAlpha(float a, float w, float slope) noexcept
{
    return std::sin(w) / 2.0F
           * std::sqrt((a + 1.0F / a) * (1.0F / slope - 1.0F) + 2.0F);
}

/** Speech: −3 dB bass, −2 dB mud, +3 dB presence. Music: half the gap to
 *  a soft reference (bass 3 dB over the mids, highs 8 dB under). */
[[nodiscard]] std::array<float, 4> targetFor(Content content,
                                             const BandLevels& b) noexcept
{
    if (content == Content::Speech) {
        return {-3.0F, -2.0F, 3.0F, 0.0F};
    }
    const float ref = b[2];
    return {((ref + 3.0F) - b[0]) * 0.5F, (ref - b[1]) * 0.25F, 0.0F,
            ((ref - 8.0F) - b[4]) * 0.5F};
}

} // namespace

Biquad lowShelf(float fs, float f0, float gainDb, float slope) noexcept
{
    const float a = std::pow(10.0F, gainDb / 40.0F);
    const float w = 2.0F * kPi * f0 / fs;
    const float cw = std::cos(w);
    const float sq = 2.0F * std::sqrt(a) * shelfAlpha(a, w, slope);
    return pack(a * ((a + 1) - (a - 1) * cw + sq),
                2 * a * ((a - 1) - (a + 1) * cw),
                a * ((a + 1) - (a - 1) * cw - sq), (a + 1) + (a - 1) * cw + sq,
                -2 * ((a - 1) + (a + 1) * cw), (a + 1) + (a - 1) * cw - sq);
}

Biquad highShelf(float fs, float f0, float gainDb, float slope) noexcept
{
    const float a = std::pow(10.0F, gainDb / 40.0F);
    const float w = 2.0F * kPi * f0 / fs;
    const float cw = std::cos(w);
    const float sq = 2.0F * std::sqrt(a) * shelfAlpha(a, w, slope);
    return pack(a * ((a + 1) + (a - 1) * cw + sq),
                -2 * a * ((a - 1) + (a + 1) * cw),
                a * ((a + 1) + (a - 1) * cw - sq), (a + 1) - (a - 1) * cw + sq,
                2 * ((a - 1) - (a + 1) * cw), (a + 1) - (a - 1) * cw - sq);
}

Biquad peakingBiquad(float fs, float f0, float gainDb, float q) noexcept
{
    const float a = std::pow(10.0F, gainDb / 40.0F);
    const float w = 2.0F * kPi * f0 / fs;
    const float al = std::sin(w) / (2.0F * q);
    const float cw = std::cos(w);
    return pack(1 + al * a, -2 * cw, 1 - al * a, 1 + al / a, -2 * cw,
                1 - al / a);
}

void AdaptiveSound::setStrength(float strength) noexcept
{
    strength_ = clampf(strength, 0.0F, 1.0F);
}

bool AdaptiveSound::active() const noexcept
{
    return std::any_of(gain_.begin(), gain_.end(),
                       [](float g) { return std::fabs(g) > kActiveDb; });
}

Content AdaptiveSound::classify(const BandLevels& b, float dt) noexcept
{
    // Speech moves the mid band by several dB at 3-6 Hz; music is steadier.
    const float fast = 1.0F - std::exp(-dt / 0.15F);
    const float slow = 1.0F - std::exp(-dt / 2.0F);
    avgMid_ += (b[2] - avgMid_) * fast;
    avgMidSlow_ += (b[2] - avgMidSlow_) * slow;
    modulation_ += (std::fabs(avgMid_ - avgMidSlow_) - modulation_) * slow;
    // Little energy below 100 Hz and above 8 kHz against the mids.
    const float mid = std::max(b[2], b[3]);
    const float raw = clampf((modulation_ - 3.0F) / 4.0F, 0, 1) * 0.5F
                      + clampf((mid - b[0] - 6.0F) / 12.0F, 0, 1) * 0.25F
                      + clampf((mid - b[4] - 10.0F) / 12.0F, 0, 1) * 0.25F;
    speechScore_ += (raw - speechScore_) * (1.0F - std::exp(-dt / 3.0F));
    if (speechScore_ > 0.6F) {
        return Content::Speech;
    }
    return speechScore_ < 0.4F ? Content::Music : Content::Unknown;
}

AdaptiveOutput AdaptiveSound::update(const BandLevels& b, float dtMs) noexcept
{
    const float dt = dtMs / 1000.0F;
    std::array<float, 4> target{};
    Content content = Content::Unknown;
    const bool silent = std::max({b[1], b[2], b[3]}) < kSilenceDb;
    if (enabled_ && !silent) {
        content = classify(b, dt);
        target = targetFor(content, b);
        for (float& t : target) {
            t = clampf(t * strength_, -kMaxBoostDb, kMaxBoostDb);
        }
    }
    const float step = kSlewDbPerSec * dt;
    for (std::size_t i = 0U; i < gain_.size(); ++i) {
        gain_[i] += clampf(target[i] - gain_[i], -step, step);
    }
    const bool speech = enabled_ && content == Content::Speech;
    return {
        .stages = {lowShelf(fs_, 100.0F, gain_[0]),
                   peakingBiquad(fs_, 300.0F, gain_[1], 1.0F),
                   peakingBiquad(fs_, 3000.0F, gain_[2], 1.2F),
                   highShelf(fs_, 8000.0F, gain_[3])},
        .gainsDb = gain_,
        .content = content,
        .bassEnhancerOn = !speech,
        .autoLevelMaxGainDb = speech ? 15.0F : 12.0F,
    };
}

} // namespace adau1452
