// uses-cert: stamp-file GOLD CC44-F0DD-212F-1598
/// @file
/// The way back from a change of scene that failed.

#include "dsp/scene_undo.hpp"

#include <algorithm>
#include <ranges>
#include <variant>

namespace dsp::mixer::scene {

namespace {

using Steps = std::vector<SceneStep>;

/// Whether the scene had that output off.
// uses-cert: stamp GOLD C39E-9F4F-0A4B-E2AF
bool wasOff(const MixScene& previous, MixerOutput output)
{
    return previous.output(output).power == OutputPower::Off;
}

/// Writes one step as the previous scene holds it, and notes the gain it
/// arrived at, which the glide back starts from.
// uses-cert: stamp GOLD C60B-E02F-0FCE-D808
struct Undo {
    /// The scene to go back to.
    const MixScene& previous;
    /// The careful room, and the one of the previous scene.
    Headroom room;
    /// The way back being built.
    SceneUndo& back;

    /// The room of the previous scene.
    // uses-cert: stamp GOLD 6C07-26DD-3BD2-6CB0
    void operator()(const WriteHeadroom& /*step*/) const
    {
        back.steps.emplace_back(WriteHeadroom{room});
    }

    /// The gain of an input.
    // uses-cert: stamp GOLD 2801-8F40-0738-B299
    void operator()(const WriteInputLevel& step) const
    {
        InputStrip strip = back.from.input(step.input);
        strip.level = step.level;
        back.from = back.from.withInput(step.input, strip);
        back.steps.emplace_back(WriteInputLevel{
            step.input, previous.input(step.input).level});
    }

    /// The mute of an input.
    // uses-cert: stamp GOLD 3E5B-F5F6-D895-0129
    void operator()(const WriteInputMute& step) const
    {
        back.steps.emplace_back(WriteInputMute{
            step.input, previous.input(step.input).mute});
    }

    /// The gain of an output that was on.
    // uses-cert: stamp GOLD AD63-BBEA-C6DB-4528
    void operator()(const WriteOutputLevel& step) const
    {
        if (wasOff(previous, step.output)) {
            return;
        }
        OutputStrip strip = back.from.output(step.output);
        // The speaker's owner moves its volume and does not tell how far it
        // came: for it the softer of the two gains stays, and that owner
        // glides from where it is, not from here.
        strip.level = step.output == MixerOutput::BtSpeaker
            ? std::min(strip.level, step.level)
            : step.level;
        back.from = *back.from.withOutput(step.output, strip);
        back.steps.emplace_back(WriteOutputLevel{
            step.output, previous.output(step.output).level});
    }

    /// The mute of an output that was on.
    // uses-cert: stamp GOLD E9E3-AC42-2FA5-2E46
    void operator()(const WriteOutputMute& step) const
    {
        if (!wasOff(previous, step.output)) {
            back.steps.emplace_back(WriteOutputMute{
                step.output, previous.output(step.output).mute});
        }
    }

    /// The matrix of an output that was on.
    // uses-cert: stamp GOLD 0D2F-41A8-8A9E-9E47
    void operator()(const WriteOutputRouting& step) const
    {
        if (!wasOff(previous, step.output)) {
            back.steps.emplace_back(WriteOutputRouting{step.output,
                crossOf(previous.output(step.output).routing)});
        }
    }

    /// The power it had; off is taken under the mute.
    // uses-cert: stamp GOLD 2FF2-6773-E627-D46E
    void operator()(const SwitchOutputPower& step) const
    {
        if (wasOff(previous, step.output)) {
            back.steps.emplace_back(
                WriteOutputMute{step.output, MuteState::Muted});
        }
        back.steps.emplace_back(SwitchOutputPower{
            step.output, previous.output(step.output).power});
    }
};

/// The lowest room among the previous scene's and the ones tried.
// uses-cert: stamp GOLD 9D2F-7A81-C67C-5784
Headroom carefulRoom(Headroom room, std::span<const SceneStep> attempted)
{
    for (const SceneStep& step : attempted) {
        if (const auto* write = std::get_if<WriteHeadroom>(&step)) {
            room = std::min(room, write->headroom);
        }
    }
    return room;
}

/// Whether a step of the list writes the room.
// uses-cert: stamp GOLD DC72-6213-5C1D-80C9
bool movesRoom(std::span<const SceneStep> attempted)
{
    return std::ranges::any_of(attempted, [](const SceneStep& step) {
        return std::holds_alternative<WriteHeadroom>(step);
    });
}

/// The undo as it begins: with little enough room for both scenes.
// uses-cert: stamp GOLD CFCF-D4B3-405D-BA55
SceneUndo startOf(const MixScene& previous,
    std::span<const SceneStep> attempted, Headroom before)
{
    SceneUndo back{previous, std::nullopt, {}};
    if (movesRoom(attempted)) {
        back.steps.emplace_back(
            WriteHeadroom{carefulRoom(before, attempted)});
    }
    return back;
}

/// Whether the step moves an output the previous scene had off: nothing of
/// its gain is written back.
// uses-cert: stamp GOLD FE2B-8A0E-0DBF-4F54
bool movesAnOffOutput(const MixScene& previous, const SceneStep& step)
{
    const auto* write = std::get_if<WriteOutputLevel>(&step);
    return write != nullptr && wasOff(previous, write->output);
}

/// The level step with another gain; other steps as they are.
// uses-cert: stamp GOLD 280A-76B3-910D-2151
SceneStep atGain(SceneStep step, ChannelGain gain)
{
    if (auto* input = std::get_if<WriteInputLevel>(&step)) {
        input->level = gain;
    }
    if (auto* output = std::get_if<WriteOutputLevel>(&step)) {
        output->level = gain;
    }
    return step;
}

/// Notes in the scene the gain that level step leaves; other steps none.
// uses-cert: stamp GOLD E5BA-48B2-44B1-036A
void standAt(MixScene& at, const SceneStep& written)
{
    if (const auto* input = std::get_if<WriteInputLevel>(&written)) {
        InputStrip strip = at.input(input->input);
        strip.level = input->level;
        at = at.withInput(input->input, strip);
    }
    if (const auto* output = std::get_if<WriteOutputLevel>(&written)) {
        OutputStrip strip = at.output(output->output);
        strip.level = output->level;
        at = *at.withOutput(output->output, strip);
    }
}

/// Starts the way back from the gain the glide of that step reached, and
/// writes it once more first.
// uses-cert: stamp GOLD 9906-A365-3B63-0CE0
void startFromReached(
    SceneUndo& back, const SceneStep& failed, ReachedGain reached)
{
    back.again = atGain(failed, reached.lastWritten);
    standAt(back.from, *back.again);
}

}  // namespace

// uses-cert: stamp GOLD 473D-3F15-1854-8641
SceneUndo undoOf(
    const MixScene& previous, const PartPlayed& played, EqBoost boost)
{
    const Headroom before = headroomFor(previous.openInputs(), boost);
    SceneUndo back = startOf(previous, played.attempted, before);
    const Undo undo{previous, before, back};
    for (const SceneStep& step : played.attempted | std::views::reverse) {
        if (!std::holds_alternative<WriteHeadroom>(step)) {
            std::visit(undo, step);
        }
    }
    if (movesRoom(played.attempted)) {
        back.steps.emplace_back(WriteHeadroom{before});
    }
    if (played.reached
        && !movesAnOffOutput(previous, played.attempted.back())) {
        startFromReached(back, played.attempted.back(), *played.reached);
    }
    return back;
}

}  // namespace dsp::mixer::scene
