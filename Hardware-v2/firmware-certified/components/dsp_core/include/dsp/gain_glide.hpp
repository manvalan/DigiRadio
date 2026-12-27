// uses-cert: stamp-file GOLD 4C7E-6078-4679-CF06
/// @file
/// Gains of v6 strips that move together in small steps.
#pragma once

#include <expected>
#include <span>

#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/param_word.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp::mixer {

/// The 8.24 word of that level.
[[nodiscard]] std::expected<ParamWord, DspError> levelWord(
    core::Level<core::ddB> level);

/// The two gain cells of one strip on their way.
// uses-cert: stamp GOLD 8EC6-2526-824D-972B
struct GainLane {
    /// The cells.
    StereoCells cells;
    /// The gain both cells were last given completely.
    ChannelGain held;
    /// The gain they go to.
    ChannelGain target;
};

/// The gain a failed glide had last given completely to the lane it was
/// writing: the one it moved from when no step of it succeeded. The chip
/// holds it, or the gain of the step that failed.
// uses-cert: stamp GOLD F6FE-82BB-0D07-6C17
struct ReachedGain {
    /// That gain.
    ChannelGain lastWritten;
};

/// Why a glide ended early, and how far it had come.
// uses-cert: stamp GOLD A78D-5B81-7C71-00BD
struct GlideFailure {
    /// The error.
    DspError cause;
    /// How far the lane that failed had come.
    ReachedGain reached;
};

/// The error alone, for who does not need how far the glide came.
// uses-cert: stamp GOLD 5411-B3E5-11CF-0BB2
[[nodiscard]] inline DspError causeOf(const GlideFailure& failure) noexcept
{
    return failure.cause;
}

/// Moves the lanes to their targets in the same number of steps, none larger
/// than kStripGainStep, with a wait between two steps. A lane already there
/// is written too, so that every target reaches the chip.
// uses-cert: stamp GOLD 006A-FCCE-1E11-9F97
class GainGlide {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD 5998-FE35-FBC9-1B16
    GainGlide(SafeloadWriter& writer, IDspDelay& delay) noexcept
        : writer_(writer), delay_(delay) {}

    /// Runs the lanes in their order within each step. Each complete step
    /// is recorded in `held`; the first error ends the glide, leaving in
    /// `held` the levels of the step before, and telling that of the lane
    /// whose write failed.
    [[nodiscard]] std::expected<void, GlideFailure> run(
        std::span<GainLane> lanes);

private:
    SafeloadWriter& writer_;
    IDspDelay& delay_;
};

}  // namespace dsp::mixer
