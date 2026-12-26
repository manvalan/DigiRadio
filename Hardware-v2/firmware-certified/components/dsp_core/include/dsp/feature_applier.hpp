// uses-cert: stamp-file GOLD 49BA-4552-FFEE-86BE
/// @file
/// Keeps the wanted sound and writes it on the running program.
#pragma once

#include <expected>
#include <optional>

#include "dsp/dsp_error.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/sound_settings.hpp"

namespace dsp {

/// Owner of the wanted sound: one curve. It belongs to the task that owns
/// the bus. A change goes to the program as that whole curve, through the
/// bank that is not heard.
// uses-cert: stamp GOLD FE60-EEFD-6279-A113
class FeatureApplier {
public:
    /// Uses the bank switch, which must outlive this object. Nothing is
    /// wanted yet: the sound is the one of the program.
    explicit FeatureApplier(mixer::EqBankSwitch& banks);

    /// Makes the curve with the change the sounding one and adopts it. On a
    /// failure the wanted sound stays as it was, the bank that was sounding
    /// is brought back at once, and the cause is returned.
    std::expected<void, DspError> change(const FeatureChange& change);

    /// Makes that curve the wanted and sounding one, as that preset or, with
    /// none, as a curve of its own. The curve already wanted only takes the
    /// name. A failure is as in change().
    std::expected<void, DspError> shape(
        const EqCurve& curve, const std::optional<PresetId>& preset);

    /// Takes the curve as the wanted one without writing it: for the sound
    /// kept from before the start. reapply() writes it.
    void seed(const EqCurve& curve, const std::optional<PresetId>& preset);

    /// How many inputs are open, for the headroom of the next load.
    // uses-cert: stamp GOLD B816-D98C-3567-D569
    void room(mixer::OpenInputCount open) noexcept { open_ = open; }

    /// The wanted curve.
    // uses-cert: stamp GOLD F1DD-A483-0C0E-AFFD
    [[nodiscard]] const EqCurve& curve() const noexcept { return curve_; }

    /// The preset the curve comes from, if it is still one.
    // uses-cert: stamp GOLD 33CF-A849-41DD-C258
    [[nodiscard]] const std::optional<PresetId>& preset() const noexcept
    {
        return preset_;
    }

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
    std::expected<void, DspError> load(const EqCurve& curve);

    mixer::EqBankSwitch& banks_;
    SoundSettings desired_{};
    EqCurve curve_;
    std::optional<PresetId> preset_;
    mixer::OpenInputCount open_ = mixer::OpenInputCount::fixed(1);
    bool stale_ = false;
};

}  // namespace dsp
