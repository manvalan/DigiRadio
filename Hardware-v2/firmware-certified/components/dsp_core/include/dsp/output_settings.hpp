// uses-cert: stamp-file GOLD F28D-2780-3927-A6DF
/// @file
/// What one output of the v6 program keeps of its own besides its strip.
#pragma once

#include <array>
#include <chrono>

#include "dsp/correction_constants.hpp"
#include "dsp/imported_biquad.hpp"

namespace dsp {

/// The stages of a correction in the text-book form they were given in; the
/// stages of an output are the first ones.
using ImportedCorrection =
    std::array<ImportedBiquad, kMaxCorrectionStages>;

/// Correction and delay of one output, as they were asked.
// uses-cert: stamp GOLD 428F-A173-8444-92B2
struct OutputSettings {
    /// The numbers as given; stages not given pass through.
    ImportedCorrection correction;
    /// The delay of the optical output; zero for the others.
    std::chrono::milliseconds delay;
};

/// Nothing asked: every stage passes through, no delay.
[[nodiscard]] OutputSettings flatOutputSettings();

}  // namespace dsp
