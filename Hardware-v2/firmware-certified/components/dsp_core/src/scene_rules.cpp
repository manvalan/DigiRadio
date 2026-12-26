// uses-cert: stamp-file GOLD 29E5-DDCD-DC66-C904
/// @file
/// The rules of the changes of a scene.

#include "dsp/scene_rules.hpp"

#include <cstddef>
#include <variant>

#include "core/unit_ranges.hpp"
#include "dsp/scene_transition.hpp"

namespace dsp::mixer::scene {

namespace {

// The level of the speaker is the volume, whose range is core::VolumeRange.
// Every gain of a strip is inside it, so no request is refused for it; should
// the two ranges part, this stops the build and asks for a refusal.
static_assert(ChannelGainRange::kMin >= core::VolumeRange::kMin &&
              ChannelGainRange::kMax <= core::VolumeRange::kMax);

/// A draft after one change, or why it cannot be made.
using Draft = std::expected<MixScene, SceneRefusal>;

/// The draft with that output strip, unless the scene refuses it.
// uses-cert: stamp GOLD B2F8-FEC7-2D16-EE07
Draft withStrip(const MixScene& draft, MixerOutput output,
                const OutputStrip& strip)
{
    // The only rule of a scene is the power of its outputs.
    return draft.withOutput(output, strip)
        .transform_error(
            [](SceneError) { return SceneRefusal{OutputAlwaysOn{}}; });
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

/// The draft with another output level.
// uses-cert: stamp GOLD 671A-FF62-6D4B-D33C
Draft changed(const MixScene& draft, const SetOutputLevel& wanted)
{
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

/// Whether the input is heard.
// uses-cert: stamp GOLD E2FD-CFE0-38D8-64F0
bool isHeard(const InputStrip& strip)
{
    return strip.mute == MuteState::Passing && !isClosed(strip.level);
}

/// Whether `after` lets more of the input through than `before`.
// uses-cert: stamp GOLD 3A14-0BD2-4CD3-1B91
bool opens(const InputStrip& before, const InputStrip& after)
{
    return isHeard(after) &&
           (!isHeard(before) || after.level.value() > before.level.value());
}

}  // namespace

// uses-cert: stamp GOLD 9B52-820E-18FD-3865
std::expected<SceneOutcome, SceneRefusal> SceneRules::apply(
    const MixScene& scene, std::span<const SceneChange> changes,
    EqBoost boost, const IInputAvailability& inputs)
{
    return drafted(scene, changes)
        .and_then([&scene, boost, &inputs](const MixScene& next) {
            return admits(scene, next, inputs).transform([&] {
                return SceneOutcome{next, transition(scene, next, boost)};
            });
        });
}

// uses-cert: stamp GOLD 7538-C739-2364-E6BB
std::expected<void, SceneRefusal> SceneRules::admits(
    const MixScene& scene, const MixScene& next,
    const IInputAvailability& inputs)
{
    for (std::size_t at = 0; at < kMixerStripCount; ++at) {
        const auto input = static_cast<MixerInput>(at);
        if (opens(scene.input(input), next.input(input)) &&
            inputs.of(input) == InputAvailability::Unavailable) {
            return std::unexpected(InputNotSelectable{input});
        }
    }
    return {};
}

}  // namespace dsp::mixer::scene
