/**
 * @file    AdaptiveSound.hpp
 * @brief   Suono adattivo per l'ADAU1452 (progetto DigiRadio_ADAU1452_v5).
 *
 * Il DSP misura cinque bande (60, 200, 800, 3000, 10000 Hz) sulla somma L+R
 * dopo il selettore: celle MOD_METER_BAND_<f>_VALUE_ADDR. Questo modulo le
 * legge a 10 Hz, riconosce parlato o musica e calcola i quattro filtri
 * dell'EQ adattivo (MOD_ADAPTIVEEQ_STAGE0..3_*), piu' due suggerimenti per
 * bass enhancer e auto volume. Spento, restituisce filtri piatti.
 *
 * Non dipende dall'hardware: il chiamante legge le celle, chiama update() e
 * scrive i coefficienti con safeload. Mai provato su una scheda.
 */
#pragma once

#include <array>
#include <cstdint>

namespace dsp {

/** Livelli delle cinque bande in dB (valore letto dal misuratore). */
struct BandLevels {
    float b60, b200, b800, b3k, b10k;
};

/** Un biquad nella convenzione del progetto: y = b0x + b1x1 + b2x2 + a1y1 + a2y2 (come i preset EQ). */
struct Biquad {
    float b0, b1, b2, a1, a2;
};

enum class Content : std::uint8_t { Unknown, Speech, Music };

struct AdaptiveOutput {
    std::array<Biquad, 4> stages;  // shelf 100 Hz, picco 300 Hz, picco 3 kHz, shelf 8 kHz
    std::array<float, 4> gainsDb;  // guadagni applicati, per l'app
    Content content;
    bool bassEnhancerOn;           // suggerito: spento sul parlato
    float autoLevelMaxGainDb;      // suggerito per MOD_AUTOLEVEL_MAX_GAIN_DB
};

class AdaptiveSound {
public:
    explicit AdaptiveSound(float fs = 48000.0F) noexcept;

    void setEnabled(bool on) noexcept { enabled_ = on; }
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }

    /** Intensita' 0..1 (0 = nessuna correzione, 1 = correzioni piene). */
    void setStrength(float s) noexcept;

    /** Da chiamare a ogni lettura dei misuratori; dtMs e' il tempo dalla lettura precedente. */
    AdaptiveOutput update(const BandLevels& in, float dtMs) noexcept;

private:
    float fs_;
    bool enabled_ = false;
    float strength_ = 0.7F;
    // Medie lente dei rapporti fra bande e della modulazione a 4 Hz tipica del parlato.
    float avgMid_ = -60.0F, avgMidSlow_ = -60.0F, modulation_ = 0.0F;
    float speechScore_ = 0.0F;
    std::array<float, 4> gain_{};  // guadagni correnti, si muovono lentamente verso il bersaglio
};

/** Biquad RBJ nella convenzione del progetto. */
Biquad lowShelf(float fs, float f0, float gainDb, float s = 0.8F) noexcept;
Biquad highShelf(float fs, float f0, float gainDb, float s = 0.8F) noexcept;
Biquad peaking(float fs, float f0, float gainDb, float q) noexcept;

} // namespace dsp
