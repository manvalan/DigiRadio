/**
 * @file    Adau1452Dsp.cpp
 * @brief   Adau1452Dsp implementation.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */

#include "adau1452/Adau1452Dsp.hpp"

#include <algorithm>
#include <cmath>

namespace adau1452 {

namespace {

[[nodiscard]] core::DspError mapError(Adau1452Error error) noexcept
{
    switch (error) {
    case Adau1452Error::NotBooted:
    case Adau1452Error::ForeignProgram:
    case Adau1452Error::CellsMissing:
    case Adau1452Error::ProgramMissing:
        return core::DspError::NotBooted;
    case Adau1452Error::InvalidParameter:
        return core::DspError::InvalidParameter;
    default:
        return core::DspError::SafeloadFailed;
    }
}

[[nodiscard]] std::expected<void, core::DspError> mapped(
    std::expected<void, Adau1452Error> result)
{
    if (!result) {
        return std::unexpected(mapError(result.error()));
    }
    return {};
}

/** Night mode: volume ceiling and stronger auto volume. Firmware choices,
 *  to judge by ear on the board. */
constexpr float kNightCeilingDb = -12.0F;
constexpr float kNightAutoLevelDb = 18.0F;
constexpr float kMaxWidth = 1.5F;
constexpr float kMaxDuckDb = 0.0F;
constexpr float kMinDuckDb = -40.0F;
constexpr float kMaxTrimDb = 12.0F;
constexpr float kMinTrimDb = -24.0F;
constexpr float kMaxExtraEqDb = 12.0F;
/** Stage 6 is the first that core::EqProfile does not reach. */
constexpr std::size_t kFirstExtraStage = 6U;
constexpr float kRewriteDb = 0.05F;

[[nodiscard]] float dbToLinear(float db) noexcept
{
    return std::pow(10.0F, db / 20.0F);
}

[[nodiscard]] core::GainDb gainOf(float db)
{
    const float clamped =
        std::clamp(db, core::GainDb::kMinDb, core::GainDb::kMaxDb);
    return core::GainDb::tryFromDb(clamped).value_or(core::GainDb::zero());
}

[[nodiscard]] FeatureSettings clamped(FeatureSettings s) noexcept
{
    s.balance = std::clamp(s.balance, -1.0F, 1.0F);
    s.width = std::clamp(s.width, 0.0F, kMaxWidth);
    s.bassIntensity = std::clamp(s.bassIntensity, 0.0F, 2.0F);
    s.duckDb = std::clamp(s.duckDb, kMinDuckDb, kMaxDuckDb);
    s.toslinkDelayMs = std::min(s.toslinkDelayMs, 150U);
    s.adaptiveStrength = std::clamp(s.adaptiveStrength, 0.0F, 1.0F);
    s.autoLevelMaxGainDb = std::clamp(s.autoLevelMaxGainDb, 0.0F, 18.0F);
    for (float& trim : s.trimDb) {
        trim = std::clamp(trim, kMinTrimDb, kMaxTrimDb);
    }
    for (ExtraEqBand& band : s.extraEq) {
        band.gainDb = std::clamp(band.gainDb, -kMaxExtraEqDb, kMaxExtraEqDb);
        band.centerHz = std::clamp(band.centerHz, 20.0F, 20000.0F);
        band.q = std::clamp(band.q, 0.1F, 10.0F);
    }
    return s;
}

[[nodiscard]] bool moved(const std::array<float, 4>& a,
                         const std::array<float, 4>& b) noexcept
{
    for (std::size_t i = 0U; i < a.size(); ++i) {
        if (std::fabs(a[i] - b[i]) > kRewriteDb) {
            return true;
        }
    }
    return false;
}

} // namespace

std::expected<void, Adau1452Error> Adau1452Dsp::applyVolume()
{
    float left = userLeftDb_ + fadeDb_;
    float right = userRightDb_ + fadeDb_;
    if (settings_.nightMode) {
        left = std::min(left, kNightCeilingDb);
        right = std::min(right, kNightCeilingDb);
    }
    if (auto sent = driver_.setMasterVolume(gainOf(left), gainOf(right));
        !sent) {
        return sent;
    }
    // v5 README: the loudness block follows the linear volume.
    const float loudness =
        settings_.loudness ? dbToLinear(std::max(left, right)) : 1.0F;
    return driver_.setLoudnessLevel(loudness);
}

std::expected<void, Adau1452Error> Adau1452Dsp::applyStereo()
{
    // Width w: out L = (1+w)/2 L + (1-w)/2 R; 0 is mono, 1 untouched.
    const float w = settings_.mono ? 0.0F : settings_.width;
    const float same = (1.0F + w) / 2.0F;
    const float cross = (1.0F - w) / 2.0F;
    const float gl = std::min(1.0F, 1.0F - settings_.balance);
    const float gr = std::min(1.0F, 1.0F + settings_.balance);
    return driver_.setStereoMatrix(same * gl, cross * gl, cross * gr,
                                   same * gr);
}

std::expected<void, Adau1452Error> Adau1452Dsp::applyBass()
{
    const bool speech = settings_.adaptive && speechSuggested_;
    const bool on = settings_.bassEnhancer && !settings_.nightMode && !speech;
    if (auto sent = driver_.setBassEnhancer(on, settings_.bassIntensity);
        !sent) {
        return sent;
    }
    float maxGain = settings_.autoLevelMaxGainDb;
    if (settings_.nightMode) {
        maxGain = kNightAutoLevelDb;
    } else if (speech) {
        maxGain = std::max(maxGain, 15.0F);
    }
    return driver_.setAutoLevelMaxGain(maxGain);
}

std::expected<void, Adau1452Error> Adau1452Dsp::applyExtraEq()
{
    for (std::size_t i = 0U; i < settings_.extraEq.size(); ++i) {
        const ExtraEqBand& band = settings_.extraEq[i];
        const auto center = core::FrequencyHz::tryFromHz(
            static_cast<std::uint32_t>(std::lround(band.centerHz)));
        const auto sent =
            band.gainDb == 0.0F || !center
                ? driver_.setEqStage(kFirstExtraStage + i, kFlatBiquad)
                : driver_.setExtraEqBand(kFirstExtraStage + i,
                                         gainOf(band.gainDb), *center, band.q);
        if (!sent) {
            return sent;
        }
    }
    return {};
}

std::expected<void, Adau1452Error> Adau1452Dsp::applyAdaptive(
    const AdaptiveOutput& out)
{
    for (std::size_t i = 0U; i < out.stages.size(); ++i) {
        if (auto sent = driver_.setAdaptiveStage(i, out.stages[i]); !sent) {
            return sent;
        }
    }
    status_.gainsDb = out.gainsDb;
    status_.content = out.content;
    return {};
}

std::expected<void, Adau1452Error> Adau1452Dsp::applyFeatures()
{
    using Step = std::expected<void, Adau1452Error> (Adau1452Dsp::*)();
    for (Step step : {&Adau1452Dsp::applyVolume, &Adau1452Dsp::applyStereo,
                      &Adau1452Dsp::applyBass, &Adau1452Dsp::applyExtraEq}) {
        if (auto sent = (this->*step)(); !sent) {
            return sent;
        }
    }
    for (std::size_t i = 0U; i < settings_.trimDb.size(); ++i) {
        if (auto sent = driver_.setSourceTrim(static_cast<TrimInput>(i),
                                              gainOf(settings_.trimDb[i]));
            !sent) {
            return sent;
        }
    }
    if (auto sent = driver_.setToslinkDelayMs(settings_.toslinkDelayMs);
        !sent) {
        return sent;
    }
    adaptive_.setEnabled(settings_.adaptive);
    adaptive_.setStrength(settings_.adaptiveStrength);
    return driver_.setTestSignal(settings_.test);
}

std::expected<void, core::DspError> Adau1452Dsp::applyProfile(
    const core::AudioProfile& profile)
{
    const std::lock_guard lock(mutex_);
    userLeftDb_ = profile.masterLeft.value();
    userRightDb_ = profile.masterRight.value();
    if (auto sent = driver_.selectSource(profile.activeSource); !sent) {
        return mapped(sent);
    }
    if (auto sent = driver_.applyEq(profile.eq); !sent) {
        return mapped(sent);
    }
    if (auto sent = driver_.setBassBoostLevel(profile.enhancements.bass);
        !sent) {
        return mapped(sent);
    }
    if (auto sent =
            driver_.setStereoSpreadLevel(profile.enhancements.stereo);
        !sent) {
        return mapped(sent);
    }
    return mapped(applyFeatures());
}

std::expected<void, core::DspError> Adau1452Dsp::setFeatures(
    const FeatureSettings& settings)
{
    const std::lock_guard lock(mutex_);
    settings_ = clamped(settings);
    return mapped(applyFeatures());
}

FeatureSettings Adau1452Dsp::features() const
{
    const std::lock_guard lock(mutex_);
    return settings_;
}

std::expected<void, core::DspError> Adau1452Dsp::setFadeDb(float db)
{
    const std::lock_guard lock(mutex_);
    const float next = std::clamp(db, core::GainDb::kMinDb, 0.0F);
    if (std::fabs(next - fadeDb_) < kRewriteDb) {
        return {};
    }
    fadeDb_ = next;
    return mapped(applyVolume());
}

std::expected<void, core::DspError> Adau1452Dsp::tick(float dtMs)
{
    const std::lock_guard lock(mutex_);
    if (!settings_.adaptive && !adaptive_.active()) {
        return {};
    }
    const auto bands = driver_.readBands();
    if (!bands) {
        return std::unexpected(mapError(bands.error()));
    }
    const AdaptiveOutput out = adaptive_.update(*bands, dtMs);
    if (moved(out.gainsDb, status_.gainsDb)) {
        if (auto sent = applyAdaptive(out); !sent) {
            return mapped(sent);
        }
    }
    status_.content = out.content;
    const bool speech = !out.bassEnhancerOn;
    if (speech != speechSuggested_) {
        speechSuggested_ = speech;
        return mapped(applyBass());
    }
    return {};
}

AdaptiveStatus Adau1452Dsp::adaptiveStatus() const
{
    const std::lock_guard lock(mutex_);
    return status_;
}

std::expected<VuLevels, core::DspError> Adau1452Dsp::readVu()
{
    auto vu = driver_.readVu();
    if (!vu) {
        return std::unexpected(mapError(vu.error()));
    }
    return *vu;
}

std::expected<BandLevels, core::DspError> Adau1452Dsp::readBands()
{
    auto bands = driver_.readBands();
    if (!bands) {
        return std::unexpected(mapError(bands.error()));
    }
    return *bands;
}

std::expected<void, core::DspError> Adau1452Dsp::selectSource(
    core::ActiveSource source)
{
    return mapped(driver_.selectSource(source));
}

std::expected<void, core::DspError> Adau1452Dsp::applyEq(
    const core::EqProfile& eq)
{
    return mapped(driver_.applyEq(eq));
}

std::expected<void, core::DspError> Adau1452Dsp::setMasterVolume(
    core::GainDb left, core::GainDb right)
{
    const std::lock_guard lock(mutex_);
    userLeftDb_ = left.value();
    userRightDb_ = right.value();
    return mapped(applyVolume());
}

std::expected<void, core::DspError> Adau1452Dsp::setEqBand(
    core::EqBandIndex band, core::GainDb gain, core::FrequencyHz center, float q)
{
    return mapped(driver_.setEqBand(band, gain, center, q));
}

std::expected<void, core::DspError> Adau1452Dsp::setBeepEnabled(bool enabled)
{
    // Ducking: the programme ramps down under the beep, then back.
    const std::lock_guard lock(mutex_);
    if (auto sent = driver_.setDucking(
            enabled ? dbToLinear(settings_.duckDb) : 1.0F);
        !sent) {
        return mapped(sent);
    }
    return mapped(driver_.setBeepEnabled(enabled));
}

std::expected<void, core::DspError> Adau1452Dsp::setBassBoostLevel(
    core::EnhanceLevel level)
{
    return mapped(driver_.setBassBoostLevel(level));
}

std::expected<void, core::DspError> Adau1452Dsp::setStereoSpreadLevel(
    core::EnhanceLevel level)
{
    return mapped(driver_.setStereoSpreadLevel(level));
}

std::expected<void, core::DspError> Adau1452Dsp::writeRawParam(
    unsigned address, float value)
{
    return mapped(driver_.writeRawParam(address, value));
}

std::expected<core::AudioLevels, core::DspError> Adau1452Dsp::readLevels()
{
    auto levels = driver_.readLevels();
    if (!levels) {
        return std::unexpected(mapError(levels.error()));
    }
    return *levels;
}

} // namespace adau1452
