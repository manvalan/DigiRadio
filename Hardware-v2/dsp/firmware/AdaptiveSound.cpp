/**
 * @file    AdaptiveSound.cpp
 * @brief   Suono adattivo: riconoscimento parlato/musica e correzione EQ lenta.
 */
#include "AdaptiveSound.hpp"

#include <algorithm>
#include <cmath>

namespace dsp {

namespace {

constexpr float kPi = 3.14159265358979F;
constexpr float kSilenceDb = -60.0F;   // sotto questo livello non si adatta nulla
constexpr float kMaxBoostDb = 6.0F;    // limite di ogni correzione
constexpr float kSlewDbPerSec = 1.5F;  // velocita' massima dei guadagni: cambi impercettibili

float clampf(float v, float lo, float hi) noexcept { return std::min(std::max(v, lo), hi); }

// Converte (b, a) normalizzati in a0 nella convenzione del progetto (a1, a2 col segno opposto).
Biquad pack(float b0, float b1, float b2, float a0, float a1, float a2) noexcept
{
    return {b0 / a0, b1 / a0, b2 / a0, -a1 / a0, -a2 / a0};
}

} // namespace

Biquad lowShelf(float fs, float f0, float gainDb, float s) noexcept
{
    const float A = std::pow(10.0F, gainDb / 40.0F), w = 2 * kPi * f0 / fs;
    const float cw = std::cos(w), al = std::sin(w) / 2 * std::sqrt((A + 1 / A) * (1 / s - 1) + 2);
    const float sq = 2 * std::sqrt(A) * al;
    return pack(A * ((A + 1) - (A - 1) * cw + sq), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sq),
                (A + 1) + (A - 1) * cw + sq, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sq);
}

Biquad highShelf(float fs, float f0, float gainDb, float s) noexcept
{
    const float A = std::pow(10.0F, gainDb / 40.0F), w = 2 * kPi * f0 / fs;
    const float cw = std::cos(w), al = std::sin(w) / 2 * std::sqrt((A + 1 / A) * (1 / s - 1) + 2);
    const float sq = 2 * std::sqrt(A) * al;
    return pack(A * ((A + 1) + (A - 1) * cw + sq), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sq),
                (A + 1) - (A - 1) * cw + sq, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sq);
}

Biquad peaking(float fs, float f0, float gainDb, float q) noexcept
{
    const float A = std::pow(10.0F, gainDb / 40.0F), w = 2 * kPi * f0 / fs;
    const float al = std::sin(w) / (2 * q), cw = std::cos(w);
    return pack(1 + al * A, -2 * cw, 1 - al * A, 1 + al / A, -2 * cw, 1 - al / A);
}

AdaptiveSound::AdaptiveSound(float fs) noexcept : fs_(fs) {}

void AdaptiveSound::setStrength(float s) noexcept { strength_ = clampf(s, 0.0F, 1.0F); }

AdaptiveOutput AdaptiveSound::update(const BandLevels& in, float dtMs) noexcept
{
    const float dt = dtMs / 1000.0F;
    std::array<float, 4> target{};  // bassi, fango, presenza, aria
    Content content = Content::Unknown;

    const bool silent = std::max({in.b200, in.b800, in.b3k}) < kSilenceDb;
    if (enabled_ && !silent) {
        // Modulazione: il parlato fa oscillare la banda media di parecchi dB a 3-6 Hz,
        // la musica e' piu' continua. Differenza fra media veloce (0,15 s) e lenta (2 s).
        const float kFast = 1 - std::exp(-dt / 0.15F), kSlow = 1 - std::exp(-dt / 2.0F);
        avgMid_ += (in.b800 - avgMid_) * kFast;
        avgMidSlow_ += (in.b800 - avgMidSlow_) * kSlow;
        modulation_ += (std::fabs(avgMid_ - avgMidSlow_) - modulation_) * kSlow;

        // Indizi di parlato: modulazione alta, poca energia sotto 100 Hz e sopra 8 kHz rispetto ai medi.
        const float mid = std::max(in.b800, in.b3k);
        const float lowGap = mid - in.b60, highGap = mid - in.b10k;
        const float raw = clampf((modulation_ - 3.0F) / 4.0F, 0, 1) * 0.5F + clampf((lowGap - 6.0F) / 12.0F, 0, 1) * 0.25F +
                          clampf((highGap - 10.0F) / 12.0F, 0, 1) * 0.25F;
        speechScore_ += (raw - speechScore_) * (1 - std::exp(-dt / 3.0F));  // decisione lenta, niente salti
        content = speechScore_ > 0.6F ? Content::Speech : (speechScore_ < 0.4F ? Content::Music : Content::Unknown);

        if (content == Content::Speech) {
            // Parlato: meno bassi e meno fango, piu' presenza per l'intelligibilita'.
            target = {-3.0F, -2.0F, +3.0F, 0.0F};
        } else {
            // Musica: bilancia lo spettro verso un riferimento morbido (bassi 3 dB sopra i medi,
            // alti 8 dB sotto), correggendo solo meta' della differenza.
            const float ref = in.b800;
            target[0] = ((ref + 3.0F) - in.b60) * 0.5F;
            target[1] = (ref - in.b200) * 0.25F;
            target[2] = 0.0F;
            target[3] = ((ref - 8.0F) - in.b10k) * 0.5F;
        }
        for (float& t : target) t = clampf(t * strength_, -kMaxBoostDb, kMaxBoostDb);
    }

    // Movimento lento verso il bersaglio; spento o in silenzio, si torna piatti alla stessa velocita'.
    const float step = kSlewDbPerSec * dt;
    for (std::size_t i = 0; i < gain_.size(); ++i) gain_[i] += clampf(target[i] - gain_[i], -step, step);

    AdaptiveOutput out{};
    out.stages = {lowShelf(fs_, 100.0F, gain_[0]), peaking(fs_, 300.0F, gain_[1], 1.0F), peaking(fs_, 3000.0F, gain_[2], 1.2F),
                  highShelf(fs_, 8000.0F, gain_[3])};
    out.gainsDb = gain_;
    out.content = content;
    out.bassEnhancerOn = !(enabled_ && content == Content::Speech);
    out.autoLevelMaxGainDb = (enabled_ && content == Content::Speech) ? 15.0F : 12.0F;
    return out;
}

} // namespace dsp

/*
 * Uso, ogni 100 ms nel task audio:
 *
 *   dsp::BandLevels lv{readDb(MOD_METER_BAND_60_VALUE_ADDR), readDb(MOD_METER_BAND_200_VALUE_ADDR),
 *                      readDb(MOD_METER_BAND_800_VALUE_ADDR), readDb(MOD_METER_BAND_3000_VALUE_ADDR),
 *                      readDb(MOD_METER_BAND_10000_VALUE_ADDR)};
 *   auto o = adaptive.update(lv, 100.0F);
 *   for (int s = 0; s < 4; ++s) safeloadBiquad(MOD_ADAPTIVEEQ_STAGE0_B0_ADDR + ..., o.stages[s]);  // 5 parole 8.24
 *   safeload(MOD_BASSENHANCER_BYPASS_ON_ADDR, o.bassEnhancerOn ? 0 : 1);   // solo se l'utente lo ha acceso
 *
 * readDb(): da verificare sulla prima scheda in che scala il Single Level Detector
 * scrive il livello (dB in 8.24 o valore lineare). Se lineare: 20 * log10(v).
 */
