// uses-cert: stamp-file GOLD 40F3-2AC2-7F8F-FC03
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

/// Writes one step as the previous scene holds it, and notes the softer
/// gain the glide back must start from.
// uses-cert: stamp GOLD 62F8-0363-1153-F538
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
    // uses-cert: stamp GOLD 8347-093A-F8AB-FAA2
    void operator()(const WriteInputLevel& step) const
    {
        InputStrip strip = back.from.input(step.input);
        strip.level = std::min(strip.level, step.level);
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
    // uses-cert: stamp GOLD A4C7-EBA2-F19D-B9A9
    void operator()(const WriteOutputLevel& step) const
    {
        if (wasOff(previous, step.output)) {
            return;
        }
        OutputStrip strip = back.from.output(step.output);
        strip.level = std::min(strip.level, step.level);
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
// uses-cert: stamp GOLD 8462-AF04-BA17-A4A4
SceneUndo startOf(const MixScene& previous,
    std::span<const SceneStep> attempted, Headroom before)
{
    SceneUndo back{previous, {}};
    if (movesRoom(attempted)) {
        back.steps.emplace_back(
            WriteHeadroom{carefulRoom(before, attempted)});
    }
    return back;
}

}  // namespace

// uses-cert: stamp GOLD 62FB-37DE-9965-91E0
SceneUndo undoOf(const MixScene& previous,
    std::span<const SceneStep> attempted, EqBoost boost)
{
    const Headroom before = headroomFor(previous.openInputs(), boost);
    SceneUndo back = startOf(previous, attempted, before);
    const Undo undo{previous, before, back};
    for (const SceneStep& step : attempted | std::views::reverse) {
        if (!std::holds_alternative<WriteHeadroom>(step)) {
            std::visit(undo, step);
        }
    }
    if (movesRoom(attempted)) {
        back.steps.emplace_back(WriteHeadroom{before});
    }
    return back;
}

}  // namespace dsp::mixer::scene
