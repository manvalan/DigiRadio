/**
 * @file    AdaptiveSound.hpp
 * @brief   Adaptive sound for the v5 ADAU1452 program.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * From Hardware-v2/dsp/firmware/AdaptiveSound.cpp (v5 DSP chain), with the
 * project's Biquad type. The DSP measures five bands (60, 200, 800, 3000,
 * 10000 Hz) of L+R after the selector; this class tells speech from music
 * and computes the four ADAPTIVEEQ stages. Switched off it ramps back to
 * flat. No hardware access: the caller reads the meters and writes the
 * stages. Never tried on a board.
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */
#pragma once

#include "adau1452/Adau1452Driver.hpp"

#include <array>
#include <cstdint>

namespace adau1452 {

/**
 * @brief    Content — what the analyser thinks is playing.
 *
 * @dname    Content
 * @return   n/a (type)
 * @pubstate Unknown while the decision is between thresholds or silent.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
enum class Content : std::uint8_t { Unknown, Speech, Music };

/**
 * @brief    AdaptiveOutput — one update's result.
 *
 * @dname    AdaptiveOutput
 * @return   n/a (type)
 * @pubstate stages: 100 Hz low shelf, 300 Hz peak, 3 kHz peak, 8 kHz high
 *           shelf. The two suggestions apply only if the user allows them.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
struct AdaptiveOutput {
    std::array<Biquad, 4> stages;
    std::array<float, 4> gainsDb;
    Content content;
    bool bassEnhancerOn;      ///< Suggested: off on speech.
    float autoLevelMaxGainDb; ///< Suggested: more levelling on speech.
};

/**
 * @brief    AdaptiveSound — speech/music detection and slow EQ correction.
 *
 * @dname    AdaptiveSound
 * @param    fs  Sample rate of the program.
 * @return   n/a (type)
 * @pubstate gains move at most 1.5 dB/s and stay within ±6 dB.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
class AdaptiveSound {
public:
    explicit AdaptiveSound(float fs = 48000.0F) noexcept : fs_(fs) {}

    void setEnabled(bool on) noexcept { enabled_ = on; }
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    /** Strength 0 (no correction) to 1 (full correction). */
    void setStrength(float strength) noexcept;
    /** True while any gain is away from 0 dB. */
    [[nodiscard]] bool active() const noexcept;

    /**
     * @brief    update — feed one reading of the band meters.
     *
     * @dname    update
     * @param    bands  dB, order of BandLevels.
     * @param    dtMs   Time since the previous reading.
     * @return   The stages to write and the suggestions.
     * @pubstate advances the smoothed decision and the gains.
     *
     * @author   Michele Bigi
     * @date     2026-12-10
     */
    [[nodiscard]] AdaptiveOutput update(const BandLevels& bands,
                                        float dtMs) noexcept;

private:
    [[nodiscard]] Content classify(const BandLevels& bands, float dt) noexcept;

    float fs_;
    bool enabled_ = false;
    float strength_ = 0.7F;
    float avgMid_ = -60.0F;
    float avgMidSlow_ = -60.0F;
    float modulation_ = 0.0F;
    float speechScore_ = 0.0F;
    std::array<float, 4> gain_{};
};

[[nodiscard]] Biquad lowShelf(float fs, float f0, float gainDb,
                              float slope = 0.8F) noexcept;
[[nodiscard]] Biquad highShelf(float fs, float f0, float gainDb,
                               float slope = 0.8F) noexcept;
[[nodiscard]] Biquad peakingBiquad(float fs, float f0, float gainDb,
                                   float q) noexcept;

} // namespace adau1452
