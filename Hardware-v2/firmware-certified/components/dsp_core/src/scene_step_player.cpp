// uses-cert: stamp-file GOLD E3FE-4E97-EF82-1F1A
/// @file
/// Carries out on the program the steps of a change of v6 scene.

#include "dsp/scene_step_player.hpp"

#include <variant>

namespace dsp::mixer::scene {

namespace {

using Done = std::expected<void, LevelFailure>;

/// The end of a step that moves no gain.
// uses-cert: stamp GOLD ECC0-6B5F-4460-F435
Done plain(std::expected<void, DspError> done)
{
    return done.transform_error([](DspError cause) {
        return LevelFailure{cause, std::nullopt};
    });
}

/// One step to the writer that carries it out.
// uses-cert: stamp GOLD BD80-7159-CC27-F49B
struct StepRunner {
    /// The scene the gains step from: a change writes each gain once.
    const MixScene& from;
    /// Who writes.
    const SceneWriters& writers;

    /// Room of the sum.
    // uses-cert: stamp GOLD 90A8-6FEF-9B48-0EA5
    Done operator()(const WriteHeadroom& step) const
    {
        return plain(writers.inputs.headroom(step.headroom));
    }

    /// Gain of an input.
    // uses-cert: stamp GOLD DFB6-8EC5-17BC-F427
    Done operator()(const WriteInputLevel& step) const
    {
        return writers.inputs
            .level(step.input, from.input(step.input).level, step.level)
            .transform_error([](const GlideFailure& failure) {
                return LevelFailure{failure.cause, failure.reached};
            });
    }

    /// Mute of an input.
    // uses-cert: stamp GOLD 55C6-9A43-CD83-26D9
    Done operator()(const WriteInputMute& step) const
    {
        return plain(writers.inputs.mute(step.input, step.mute));
    }

    /// Gain of an output.
    // uses-cert: stamp GOLD 6AE6-D4FB-DDA3-963B
    Done operator()(const WriteOutputLevel& step) const
    {
        return writers.outputs.level(
            step.output, from.output(step.output).level, step.level);
    }

    /// Mute of an output.
    // uses-cert: stamp GOLD B9BC-B47F-BE48-3795
    Done operator()(const WriteOutputMute& step) const
    {
        return plain(writers.outputs.mute(step.output, step.mute));
    }

    /// Matrix of an output.
    // uses-cert: stamp GOLD 2F0F-8070-A92F-9B8E
    Done operator()(const WriteOutputRouting& step) const
    {
        return plain(writers.outputs.routing(step.output, step.cross));
    }

    /// Power of an output.
    // uses-cert: stamp GOLD 12FF-A18C-382B-549A
    Done operator()(const SwitchOutputPower& step) const
    {
        return plain(writers.power.set(step.output, step.power));
    }
};

}  // namespace

// uses-cert: stamp GOLD 49CE-4D6B-D0D7-1D60
std::expected<void, StepFailure> SceneStepPlayer::play(
    const MixScene& from, std::span<const SceneStep> steps)
{
    const StepRunner runner{from, writers_};
    for (const SceneStep& step : steps) {
        const Done done = std::visit(runner, step);
        if (!done) {
            return std::unexpected(
                StepFailure{step, done.error().cause, done.error().reached});
        }
    }
    return {};
}

}  // namespace dsp::mixer::scene
