// uses-cert: stamp-file GOLD FCBB-8EB4-D22F-C9A2
/// @file
/// Carries out on the program the steps of a change of v6 scene.
#pragma once

#include <expected>
#include <optional>
#include <span>

#include "dsp/dsp_error.hpp"
#include "dsp/gain_glide.hpp"
#include "dsp/input_strip_writer.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/output_power_port.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/scene_step.hpp"

namespace dsp::mixer::scene {

/// Who carries out the steps. All must outlive the player.
// uses-cert: stamp GOLD 4DB0-B2C7-DAC7-3871
struct SceneWriters {
    /// Input strips and headroom.
    InputStripWriter& inputs;
    /// Output strips.
    OutputStripWriter& outputs;
    /// Power of the outputs.
    IOutputPowerSwitch& power;
};

/// The step that could not be carried out, and why.
// uses-cert: stamp GOLD 53C4-0A5E-41EA-78B3
struct StepFailure {
    /// The step; those before it were written, those after it were not.
    SceneStep step;
    /// The error.
    DspError cause;
    /// How far the gain came; only a failed level step has one, and not
    /// that of the speaker.
    std::optional<ReachedGain> reached;
};

/// Plays the steps of scene::transition() in their order.
// uses-cert: stamp GOLD 463D-62F4-617D-8FE9
class SceneStepPlayer {
public:
    /// Uses the writers.
    // uses-cert: stamp GOLD 0120-AF66-FA24-5E17
    explicit SceneStepPlayer(SceneWriters writers) noexcept
        : writers_(writers) {}

    /// Plays the steps. `from` is the scene the program holds: gains step
    /// from it. The first failure ends the play; nothing is undone.
    [[nodiscard]] std::expected<void, StepFailure> play(
        const MixScene& from, std::span<const SceneStep> steps);

private:
    SceneWriters writers_;
};

}  // namespace dsp::mixer::scene
