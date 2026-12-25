// uses-cert: stamp-file GOLD 93B3-5D2F-6FF8-06B8
/// @file
/// The rules of the changes of a scene.

#include "dsp/scene_rules.hpp"

#include <variant>

#include "dsp/scene_rules_constants.hpp"
#include "dsp/scene_transition.hpp"

namespace dsp::mixer::scene {

namespace {

/// A draft after one change, or why it cannot be made.
using Draft = std::expected<MixScene, SceneRefusal>;

/// The draft with that output strip, unless the scene refuses it.
// uses-cert: stamp GOLD EA63-EFDF-8BF0-4A4B
Draft withStrip(const MixScene& draft, MixerOutput output,
                const OutputStrip& strip)
{
    // The only rule of a scene is the power of its outputs.
    return draft.withOutput(output, strip)
        .transform_error(
            [](SceneError) { return SceneRefusal::OutputAlwaysOn; });
}

/// The draft with another input level.
// uses-cert: stamp GOLD ADB7-10CA-8933-C336
Draft changed(const MixScene& draft, const SetInputLevel& wanted)
{
    InputStrip strip = draft.input(wanted.input);
    strip.level = wanted.level;
    return draft.withInput(wanted.input, strip);
}

/// The draft with another input mute.
// uses-cert: stamp GOLD 1F7E-3C3C-E7D4-FD8B
Draft changed(const MixScene& draft, const SetInputMute& wanted)
{
    InputStrip strip = draft.input(wanted.input);
    strip.mute = wanted.mute;
    return draft.withInput(wanted.input, strip);
}

/// Whether that output may be given that level.
// uses-cert: stamp GOLD 8F46-2A56-4B34-E24F
bool levelAllowed(MixerOutput output, ChannelGain level)
{
    return output != MixerOutput::BtSpeaker ||
           level.value() <= kSpeakerCeiling;
}

/// The draft with another output level.
// uses-cert: stamp GOLD E459-1B61-7BAB-1F01
Draft changed(const MixScene& draft, const SetOutputLevel& wanted)
{
    if (!levelAllowed(wanted.output, wanted.level)) {
        return std::unexpected(SceneRefusal::AboveSpeakerCeiling);
    }
    OutputStrip strip = draft.output(wanted.output);
    strip.level = wanted.level;
    return withStrip(draft, wanted.output, strip);
}

/// The draft with another output mute.
// uses-cert: stamp GOLD 3004-14D7-0431-DB06
Draft changed(const MixScene& draft, const SetOutputMute& wanted)
{
    OutputStrip strip = draft.output(wanted.output);
    strip.mute = wanted.mute;
    return withStrip(draft, wanted.output, strip);
}

/// The draft with another output routing.
// uses-cert: stamp GOLD 2CC8-2644-370F-D29F
Draft changed(const MixScene& draft, const SetOutputRouting& wanted)
{
    OutputStrip strip = draft.output(wanted.output);
    strip.routing = wanted.routing;
    return withStrip(draft, wanted.output, strip);
}

/// The draft with another output power.
// uses-cert: stamp GOLD 63EF-D558-9013-3113
Draft changed(const MixScene& draft, const SetOutputPower& wanted)
{
    OutputStrip strip = draft.output(wanted.output);
    strip.power = wanted.power;
    return withStrip(draft, wanted.output, strip);
}

/// The scene with all the changes, or the first refusal.
// uses-cert: stamp GOLD 5B19-FFA2-BD13-2EE1
Draft drafted(const MixScene& scene, std::span<const SceneChange> changes)
{
    MixScene draft = scene;
    for (const SceneChange& change : changes) {
        const Draft next = std::visit(
            [&draft](const auto& wanted) { return changed(draft, wanted); },
            change);
        if (!next) {
            return next;
        }
        draft = *next;
    }
    return draft;
}

}  // namespace

// uses-cert: stamp GOLD 545D-51CC-BE00-DF98
std::expected<SceneOutcome, SceneRefusal> SceneRules::apply(
    const MixScene& scene, std::span<const SceneChange> changes,
    EqBoost boost)
{
    return drafted(scene, changes)
        .transform([&scene, boost](const MixScene& next) {
            return SceneOutcome{next, transition(scene, next, boost)};
        });
}

}  // namespace dsp::mixer::scene
