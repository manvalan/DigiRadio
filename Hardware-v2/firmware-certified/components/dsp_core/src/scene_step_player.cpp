// uses-cert: stamp-file GOLD 2E69-25F8-2473-6B30
/// @file
/// Carries out on the program the steps of a change of v6 scene.

#include "dsp/scene_step_player.hpp"

#include <variant>

namespace dsp::mixer::scene {

namespace {

using Done = std::expected<void, DspError>;

/// One step to the writer that carries it out.
// uses-cert: stamp GOLD D301-18ED-BB38-2057
struct StepRunner {
    /// The scene the gains step from: a change writes each gain once.
    const MixScene& from;
    /// Who writes.
    const SceneWriters& writers;

    /// Room of the sum.
    // uses-cert: stamp GOLD 8F00-8601-525F-F9CE
    Done operator()(const WriteHeadroom& step) const
    {
        return writers.inputs.headroom(step.headroom);
    }

    /// Gain of an input.
    // uses-cert: stamp GOLD D953-1E5B-6966-0C2C
    Done operator()(const WriteInputLevel& step) const
    {
        return writers.inputs.level(
            step.input, from.input(step.input).level, step.level);
    }

    /// Mute of an input.
    // uses-cert: stamp GOLD 86AC-FBDC-4A1A-D037
    Done operator()(const WriteInputMute& step) const
    {
        return writers.inputs.mute(step.input, step.mute);
    }

    /// Gain of an output.
    // uses-cert: stamp GOLD 6AE6-D4FB-DDA3-963B
    Done operator()(const WriteOutputLevel& step) const
    {
        return writers.outputs.level(
            step.output, from.output(step.output).level, step.level);
    }

    /// Mute of an output.
    // uses-cert: stamp GOLD 078D-0002-CB96-D63A
    Done operator()(const WriteOutputMute& step) const
    {
        return writers.outputs.mute(step.output, step.mute);
    }

    /// Matrix of an output.
    // uses-cert: stamp GOLD 70A5-6E60-84A8-5FE7
    Done operator()(const WriteOutputRouting& step) const
    {
        return writers.outputs.routing(step.output, step.cross);
    }

    /// Power of an output.
    // uses-cert: stamp GOLD CB95-014B-1DBB-1BF6
    Done operator()(const SwitchOutputPower& step) const
    {
        return writers.power.set(step.output, step.power);
    }
};

}  // namespace

// uses-cert: stamp GOLD F772-25D3-1CFB-DD82
std::expected<void, StepFailure> SceneStepPlayer::play(
    const MixScene& from, std::span<const SceneStep> steps)
{
    const StepRunner runner{from, writers_};
    for (const SceneStep& step : steps) {
        const Done done = std::visit(runner, step);
        if (!done) {
            return std::unexpected(StepFailure{step, done.error()});
        }
    }
    return {};
}

}  // namespace dsp::mixer::scene
