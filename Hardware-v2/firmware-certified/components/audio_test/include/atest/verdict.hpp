// uses-cert: stamp-file GOLD 3E20-5D88-6F0A-FD52
/// @file
/// The steps every line shares, and the judgement of what they measured.
///
/// A step that cannot go on gives the result of the line as its error, so
/// that steps chain with and_then.
#pragma once

#include <expected>

#include "atest/ports.hpp"
#include "atest/report.hpp"

namespace atest {

/// A step that went well, or the result that ends the line.
using Step = std::expected<void, LineResult>;

/// A measure, or the result that ends the line.
using Measured = std::expected<dsp::StereoLevel, LineResult>;

/// Both measures, or the result that ends the line.
using Contrasted = std::expected<Contrast, LineResult>;

/// A command or measure of the DSP as a step: Busy is NotRun, any other
/// failure is Fail.
[[nodiscard]] LineResult dspResult(dsp::ProbeError cause);

/// A command of the DSP as a step.
[[nodiscard]] Step dspStep(const std::expected<void, dsp::ProbeError>& done);

/// Waits, then measures the meter now.
[[nodiscard]] Measured measureAfter(const Bench& bench,
    dsp::StereoMeter meter, core::Delay<core::ms> settle);

/// Pass when both channels are at least `least` with the source on and fall
/// by kContrast when it is silenced; the measures that ended the line
/// otherwise.
[[nodiscard]] LineResult judge(
    const Contrasted& measured, core::Level<core::ddBFS> least);

}  // namespace atest
