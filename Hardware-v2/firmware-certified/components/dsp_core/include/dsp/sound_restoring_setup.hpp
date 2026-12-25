// uses-cert: stamp-file GOLD A5D2-77A6-6398-41A9
/// @file
/// The wanted equalizer and input levels as part of the DSP start-up.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/program_setup.hpp"

namespace dsp {

/// Completes the program with another setup first, then writes the wanted
/// equalizer into it and the level of the input it listens to, so that the
/// chip is Running only with all in.
// uses-cert: stamp GOLD 9090-A9F0-11FF-9DFC
class SoundRestoringSetup final : public IProgramSetup {
public:
    /// All must outlive this object.
    // uses-cert: stamp GOLD 9763-8D7F-620C-DD99
    SoundRestoringSetup(IProgramSetup& first, FeatureApplier& features,
                        ListeningDesk& desk) noexcept
        : first_(first), features_(features), desk_(desk) {}

    /// A failure of the first setup is returned and nothing else is written.
    /// A band that cannot be written does not fail the start-up: it stays
    /// marked and the DSP task tries it again. A level of the input heard
    /// that cannot be written does: nothing would write it again, and the
    /// input would be heard louder than the user left it.
    [[nodiscard]] std::expected<void, DspError> apply() override;

private:
    IProgramSetup& first_;
    FeatureApplier& features_;
    ListeningDesk& desk_;
};

}  // namespace dsp
