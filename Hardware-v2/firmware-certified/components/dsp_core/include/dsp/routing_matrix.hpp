// uses-cert: stamp-file GOLD FA23-60C2-E01B-009D
/// @file
/// The gains that route the two input channels of an output to its two
/// output channels. Pure functions.
#pragma once

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/param_word.hpp"

namespace dsp::mixer {

/// Linear gain from nothing to the whole signal, in hundredths.
using CrossGain =
    core::Bounded<core::Ratio<core::percent>, core::PercentRange>;

/// The four gains of one output, named from input to output.
// uses-cert: stamp GOLD E971-7228-6E46-C10E
struct StereoCross {
    /// Left input on the left output.
    CrossGain leftToLeft;
    /// Right input on the left output.
    CrossGain rightToLeft;
    /// Left input on the right output.
    CrossGain leftToRight;
    /// Right input on the right output.
    CrossGain rightToRight;

    /// Same gains.
    [[nodiscard]] bool operator==(const StereoCross&) const = default;
};

/// The 8.24 word the chip holds for that gain.
[[nodiscard]] ParamWord crossWord(CrossGain gain);

/// The gains of that routing.
[[nodiscard]] StereoCross crossOf(StereoRouting routing);

}  // namespace dsp::mixer
