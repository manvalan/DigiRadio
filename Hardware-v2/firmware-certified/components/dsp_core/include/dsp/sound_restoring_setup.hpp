// uses-cert: stamp-file GOLD 1AFA-259E-4D92-5F8D
/// @file
/// The wanted sound as part of the DSP start-up.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/enhancement_applier.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/program_setup.hpp"

namespace dsp {

/// Completes the program with another setup first and then writes the wanted
/// equalizer and the wanted stereo and bass levels into it, so that the chip
/// is Running only with all of them in.
// uses-cert: stamp GOLD F4F1-EAD3-6593-E33D
class SoundRestoringSetup final : public IProgramSetup {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 2EAF-842F-5884-C328
    SoundRestoringSetup(IProgramSetup& first, FeatureApplier& features,
                        EnhancementApplier& enhancements) noexcept
        : first_(first), features_(features), enhancements_(enhancements) {}

    /// A failure of the first setup is returned and nothing else is written.
    /// A band or level that cannot be written does not fail the start-up: it
    /// stays marked and the DSP task tries it again.
    [[nodiscard]] std::expected<void, DspError> apply() override;

private:
    IProgramSetup& first_;
    FeatureApplier& features_;
    EnhancementApplier& enhancements_;
};

}  // namespace dsp
