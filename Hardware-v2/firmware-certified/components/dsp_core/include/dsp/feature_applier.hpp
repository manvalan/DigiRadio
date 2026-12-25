// uses-cert: stamp-file GOLD 5BA0-3F46-D0BA-1F8C
/// @file
/// Keeps the wanted sound and writes it on the running program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/sound_settings.hpp"

namespace dsp {

/// Owner of the wanted sound. It belongs to the task that owns the bus. A
/// change goes to the program as one whole curve, through the bank that is
/// not heard.
// uses-cert: stamp GOLD 88E9-5973-5557-E787
class FeatureApplier {
public:
    /// Uses the bank switch, which must outlive this object. Nothing is
    /// wanted yet: the sound is the one of the program.
    // uses-cert: stamp GOLD 25D7-C1CA-8B4C-5884
    explicit FeatureApplier(mixer::EqBankSwitch& banks) noexcept
        : banks_(banks) {}

    /// Makes the curve with the change the sounding one and adopts it. On a
    /// failure the wanted sound stays as it was, the bank that was sounding
    /// is brought back at once, and the cause is returned.
    std::expected<void, DspError> change(const FeatureChange& change);

    /// Loads the wanted curve again if the chip may not hold it; with
    /// nothing to do it touches nothing.
    std::expected<void, DspError> reapply();

    /// For when the chip may have lost its program: the banks are those of a
    /// downloaded program, and a wanted band must be loaded again. It writes
    /// nothing.
    void invalidate() noexcept;

    /// The wanted sound.
    // uses-cert: stamp GOLD F353-79D4-D0D2-3DFC
    [[nodiscard]] const SoundSettings& desired() const noexcept
    {
        return desired_;
    }

private:
    std::expected<void, DspError> load(const SoundSettings& sound);

    mixer::EqBankSwitch& banks_;
    SoundSettings desired_{};
    bool stale_ = false;
};

}  // namespace dsp
