// uses-cert: stamp-file GOLD 9547-7AD5-264E-69F0
/// @file
/// Changes the listened input of program v6 by crossing the input volumes.
#pragma once

#include <array>
#include <expected>
#include <optional>

#include "dsp/dsp_error.hpp"
#include "dsp/gain_glide.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/input_strip_writer.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"

namespace dsp::mixer {

/// A change of the listened input.
// uses-cert: stamp GOLD 32A3-C464-2A6F-E804
struct SourceChange {
    /// The input that falls to closed.
    MixerInput from;
    /// The input that rises; the same as `from` only moves its gain.
    MixerInput to;
    /// The gain `to` ends at, open.
    ChannelGain level;
};

/// A change not completed yet: what it started from and how far it got.
// uses-cert: stamp GOLD 4A66-6F8A-C43E-B404
struct CrossfadeCourse {
    /// What was asked.
    SourceChange change;
    /// The strip of `from` before the change.
    InputStrip leaving;
    /// The strip of `to` before the change.
    InputStrip entering;
    /// The leaving lane, then the entering one, with the gains reached.
    std::array<GainLane, 2> lanes;
    /// The headroom before the change.
    Headroom roomBefore;
    /// The headroom after it.
    Headroom roomAfter;
};

/// Crosses two inputs in equal steps: at each step the old one falls before
/// the new one rises, neither ever passes its target or its start, and the
/// headroom is never the smaller of the two needed while both move. Not for
/// use from two tasks.
// uses-cert: stamp GOLD 5EF5-DD68-DC58-B1DA
class SourceCrossfade {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD E065-FAF0-808E-C2DE
    explicit SourceCrossfade(InputStripWriter& writer) noexcept
        : writer_(writer) {}

    /// The scene the program holds once that change is done.
    [[nodiscard]] static MixScene sceneAfter(
        const MixScene& playing, const SourceChange& change);

    /// Crosses from the scene the program holds. A course left by a failure
    /// is settled first. On an error the program is part way: each of the
    /// two inputs holds, on both channels and within one step of each
    /// other, a gain between its start and its target; a new input that was
    /// muted may be open; the headroom is the old one or the more careful.
    /// Call settle(); until then the course is remembered.
    [[nodiscard]] std::expected<void, DspError> fade(const MixScene& playing,
        const SourceChange& change, EqBoost boost);

    /// Brings a failed change back to the scene it started from: the old
    /// input at its gain, the new one as it was. It writes nothing when no
    /// change is pending; after an error it can be called again. Its steps are
    /// three times those of the change, see kStripRecoveryStep.
    [[nodiscard]] std::expected<void, DspError> settle();

    /// Whether a failed change still waits to be brought back.
    // uses-cert: stamp GOLD D0B4-5D15-BF89-BE6E
    [[nodiscard]] bool pending() const noexcept { return course_.has_value(); }

    /// Call after each download: nothing is pending. It writes nothing.
    // uses-cert: stamp GOLD 207B-5755-6781-BE57
    void reset() noexcept { course_.reset(); }

private:
    std::expected<void, DspError> carry();

    InputStripWriter& writer_;
    std::optional<CrossfadeCourse> course_;
};

}  // namespace dsp::mixer
