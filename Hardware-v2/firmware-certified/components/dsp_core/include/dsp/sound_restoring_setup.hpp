// uses-cert: stamp-file GOLD 4144-3532-C362-A90C
/// @file
/// The wanted equalizer as part of the DSP start-up.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/program_setup.hpp"

namespace dsp {

/// Completes the program with another setup first and then writes the wanted
/// equalizer into it, so that the chip is Running only with both in.
// uses-cert: stamp GOLD 0C6F-1F40-DDB7-F3FC
class SoundRestoringSetup final : public IProgramSetup {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 94A7-D7C8-4EDD-D771
    SoundRestoringSetup(IProgramSetup& first,
                        FeatureApplier& features) noexcept
        : first_(first), features_(features) {}

    /// A failure of the first setup is returned and no band is written. A
    /// band that cannot be written does not fail the start-up: it stays
    /// marked and the DSP task tries it again.
    [[nodiscard]] std::expected<void, DspError> apply() override;

private:
    IProgramSetup& first_;
    FeatureApplier& features_;
};

}  // namespace dsp
