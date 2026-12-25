// uses-cert: stamp-file GOLD 5BBA-51BD-C1EE-4026
/// @file
/// The wanted equalizer and input levels as part of the DSP start-up.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/scene_desk.hpp"
#include "dsp/program_setup.hpp"

namespace dsp {

/// Completes the program with another setup first, then writes into it the
/// wanted equalizer and the sound the desk holds, so that the chip is
/// Running only with all in.
// uses-cert: stamp GOLD 65F8-9ED8-B92E-9199
class SoundRestoringSetup final : public IProgramSetup {
public:
    /// All must outlive this object.
    // uses-cert: stamp GOLD 4790-6624-B8B2-C21F
    SoundRestoringSetup(IProgramSetup& first, FeatureApplier& features,
                        mixer::SceneDesk& scenes) noexcept
        : first_(first), features_(features), scenes_(scenes) {}

    /// A failure of the first setup is returned and nothing else is written.
    /// A band that cannot be written does not fail the start-up: it stays
    /// marked and the DSP task tries it again. A strip or a correction that
    /// cannot be written does: see SceneDesk::restore.
    [[nodiscard]] std::expected<void, DspError> apply() override;

private:
    IProgramSetup& first_;
    FeatureApplier& features_;
    mixer::SceneDesk& scenes_;
};

}  // namespace dsp
