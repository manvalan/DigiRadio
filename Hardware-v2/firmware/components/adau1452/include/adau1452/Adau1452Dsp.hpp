/**
 * @file    Adau1452Dsp.hpp
 * @brief   core::IDsp over Adau1452Driver.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */
#pragma once

#include "adau1452/AdaptiveSound.hpp"
#include "adau1452/Adau1452Driver.hpp"

#include "core/IDsp.hpp"

#include <array>
#include <cstdint>
#include <mutex>

namespace adau1452 {

/**
 * @brief    ExtraEqBand — one of the EQ stages 6-9 (peaking).
 *
 * @dname    ExtraEqBand
 * @return   n/a (type)
 * @pubstate 0 dB leaves the stage flat whatever the centre.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
struct ExtraEqBand {
    float gainDb;
    float centerHz;
    float q;
};

/**
 * @brief    FeatureSettings — v2 audio settings that core::AudioProfile
 *           does not carry.
 *
 * @dname    FeatureSettings
 * @return   n/a (type)
 * @pubstate plain values; Adau1452Dsp::setFeatures() clamps them.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
struct FeatureSettings {
    float balance = 0.0F;         ///< −1 left only, 0 centre, +1 right only.
    float width = 1.0F;           ///< 0 mono, 1 as recorded, 1.5 widest.
    bool mono = false;
    bool loudness = true;         ///< Bass lift that follows the volume.
    bool nightMode = false;
    bool bassEnhancer = true;     ///< Super Bass.
    float bassIntensity = 1.0F;   ///< Scale of the compiled intensity, 0-2.
    float duckDb = -12.0F;        ///< Programme drop while the beep plays.
    unsigned toslinkDelayMs = 0U; ///< 0-150.
    bool adaptive = false;
    float adaptiveStrength = 0.7F;
    float autoLevelMaxGainDb = 12.0F;
    std::array<float, 3> trimDb = {}; ///< Radio, BT1058, ESP32.
    std::array<ExtraEqBand, 4> extraEq = {{{0.0F, 31.0F, 1.0F},
                                           {0.0F, 4000.0F, 1.0F},
                                           {0.0F, 8000.0F, 1.0F},
                                           {0.0F, 16000.0F, 1.0F}}};
    TestSignal test = TestSignal::Off;
};

/**
 * @brief    AdaptiveStatus — last adaptive sound decision, for the app.
 *
 * @dname    AdaptiveStatus
 * @return   n/a (type)
 * @pubstate copied out under the lock.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
struct AdaptiveStatus {
    Content content = Content::Unknown;
    std::array<float, 4> gainsDb = {};
};

/**
 * @brief    Adau1452Dsp — core::IDsp over Adau1452Driver, plus the v5
 *           features: maps driver errors onto core::DspError.
 *
 * @dname    Adau1452Dsp
 * @param    driver  Driver with static lifetime.
 * @return   n/a (type)
 * @pubstate holds a reference only.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
class Adau1452Dsp final : public core::IDsp {
public:
    explicit Adau1452Dsp(Adau1452Driver& driver) : driver_(driver) {}

    [[nodiscard]] std::expected<void, core::DspError> applyProfile(
        const core::AudioProfile& profile) override;
    [[nodiscard]] std::expected<void, core::DspError> selectSource(
        core::ActiveSource source) override;
    [[nodiscard]] std::expected<void, core::DspError> applyEq(
        const core::EqProfile& eq) override;
    [[nodiscard]] std::expected<void, core::DspError> setMasterVolume(
        core::GainDb left, core::GainDb right) override;
    [[nodiscard]] std::expected<void, core::DspError> setEqBand(
        core::EqBandIndex band, core::GainDb gain, core::FrequencyHz center,
        float q) override;
    [[nodiscard]] std::expected<void, core::DspError> setBeepEnabled(
        bool enabled) override;
    [[nodiscard]] std::expected<void, core::DspError> setBassBoostLevel(
        core::EnhanceLevel level) override;
    [[nodiscard]] std::expected<void, core::DspError> setStereoSpreadLevel(
        core::EnhanceLevel level) override;
    [[nodiscard]] std::expected<void, core::DspError> writeRawParam(
        unsigned address, float value) override;
    [[nodiscard]] std::expected<core::AudioLevels, core::DspError> readLevels()
        override;

    /**
     * @brief    setFeatures — store and apply the v2 settings.
     *
     * @dname    setFeatures
     * @param    settings  New values, clamped to their ranges.
     * @return   Ok, or the first DSP error (the values are kept anyway and
     *           applied again with the next profile).
     * @pubstate replaces the stored settings.
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] std::expected<void, core::DspError> setFeatures(
        const FeatureSettings& settings);
    [[nodiscard]] FeatureSettings features() const;

    /**
     * @brief    setFadeDb — extra attenuation on top of the user volume.
     *
     * @dname    setFadeDb
     * @param    db  0 or less; the sleep timer fade writes it.
     * @return   Ok, or DspError.
     * @pubstate the master is written again only when it changes.
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] std::expected<void, core::DspError> setFadeDb(float db);

    /**
     * @brief    tick — run the adaptive sound once.
     *
     * @dname    tick
     * @param    dtMs  Time since the previous tick, about 100 ms.
     * @return   Ok, or DspError.
     * @pubstate reads the band meters only while the feature is on or still
     *           ramping back to flat; writes the stages only when they move.
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] std::expected<void, core::DspError> tick(float dtMs);
    [[nodiscard]] AdaptiveStatus adaptiveStatus() const;
    [[nodiscard]] std::expected<VuLevels, core::DspError> readVu();
    [[nodiscard]] std::expected<BandLevels, core::DspError> readBands();
    [[nodiscard]] bool foreignProgram() const noexcept
    {
        return driver_.foreignProgram();
    }

private:
    [[nodiscard]] std::expected<void, Adau1452Error> applyVolume();
    [[nodiscard]] std::expected<void, Adau1452Error> applyStereo();
    [[nodiscard]] std::expected<void, Adau1452Error> applyBass();
    [[nodiscard]] std::expected<void, Adau1452Error> applyFeatures();
    [[nodiscard]] std::expected<void, Adau1452Error> applyExtraEq();
    [[nodiscard]] std::expected<void, Adau1452Error> applyAdaptive(
        const AdaptiveOutput& out);

    Adau1452Driver& driver_;
    mutable std::recursive_mutex mutex_;
    FeatureSettings settings_;
    float userLeftDb_ = -6.0F;
    float userRightDb_ = -6.0F;
    float fadeDb_ = 0.0F;
    AdaptiveSound adaptive_;
    AdaptiveStatus status_;
    bool speechSuggested_ = false;
};

} // namespace adau1452
