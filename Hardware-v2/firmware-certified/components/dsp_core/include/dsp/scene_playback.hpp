// uses-cert: stamp-file GOLD 8707-B42A-7BB2-5FDE
/// @file
/// Plays a change of scene so that it is never left applied in part.
#pragma once

#include <expected>
#include <optional>
#include <span>

#include "dsp/dsp_error.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_step.hpp"
#include "dsp/scene_step_player.hpp"
#include "dsp/scene_undo.hpp"

namespace dsp::mixer::scene {

/// A change of scene: what played and what to do.
// uses-cert: stamp GOLD 11FC-FFBC-B208-0AA3
struct SceneMove {
    /// The scene the program holds.
    const MixScene& from;
    /// The steps to the new one.
    std::span<const SceneStep> steps;
    /// The boost of the curve heard.
    EqBoost boost;
};

/// The player with its way back. Not for use from two tasks.
// uses-cert: stamp GOLD 6DC3-034C-67DF-894F
class ScenePlayback {
public:
    /// Uses the writers, which must outlive this object.
    // uses-cert: stamp GOLD 4E0F-288B-C5B7-5059
    explicit ScenePlayback(SceneWriters writers) noexcept
        : player_(writers) {}

    /// Plays the move, after settling an older way back. When a step fails
    /// the previous scene is written back at once and the cause returned; if
    /// that fails too it is remembered for settle(). A power switch that was
    /// refused is not undone: nothing was touched.
    [[nodiscard]] std::expected<void, DspError> play(const SceneMove& move);

    /// Finishes a way back left part way; writes nothing without one.
    [[nodiscard]] std::expected<void, DspError> settle();

    /// Whether a way back still waits.
    // uses-cert: stamp GOLD BA13-2D89-B91F-33EB
    [[nodiscard]] bool pending() const noexcept { return undo_.has_value(); }

    /// Call after each download: nothing is pending. It writes nothing.
    // uses-cert: stamp GOLD 1D0E-98B7-F6FC-B348
    void reset() noexcept { undo_.reset(); }

private:
    /// Writes the reached gain once more, when one waits for it.
    [[nodiscard]] std::expected<void, DspError> writeReachedAgain();

    /// Plays the steps of the way back, noting where each gain comes to, so
    /// that another attempt starts from there.
    [[nodiscard]] std::expected<void, DspError> goBack();

    SceneStepPlayer player_;
    std::optional<SceneUndo> undo_;
};

}  // namespace dsp::mixer::scene
