// uses-cert: stamp-file GOLD 7512-ACEA-B9C2-B7E9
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

/// Moves the lanes to their targets in the same number of steps, none larger
/// than kStripGainStep unless another is asked, with a wait between two
/// steps. A lane already there is written too, so that every target reaches
/// the chip.
// uses-cert: stamp GOLD 6269-F1AB-882F-671E
class GainGlide {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD 5998-FE35-FBC9-1B16
    GainGlide(SafeloadWriter& writer, IDspDelay& delay) noexcept
        : writer_(writer), delay_(delay) {}

    /// Runs the lanes in their order within each step. Each complete step
    /// is recorded in `held`; the first error ends the glide, leaving in
    /// `held` the levels of the step before.
    [[nodiscard]] std::expected<void, DspError> run(
        std::span<GainLane> lanes);

    /// The same with steps no larger than the one asked.
    [[nodiscard]] std::expected<void, DspError> run(
        std::span<GainLane> lanes, core::Level<core::ddB> largest);

private:
    SafeloadWriter& writer_;
    IDspDelay& delay_;
};

}  // namespace dsp::mixer
