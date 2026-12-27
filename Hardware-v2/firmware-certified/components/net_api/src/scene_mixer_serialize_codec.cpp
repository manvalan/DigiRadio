// uses-cert: stamp-file GOLD 1E87-7603-B8E7-87C6
/// @file
/// The v6 mixer as the app reads it.

#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/mixer_keys.hpp"
#include "api/scene_mixer_codec.hpp"
#include "api/sound_v6_keys.hpp"
#include "dsp/mix_scene_constants.hpp"
#include "dsp/mixer_names.hpp"
#include "mixer_json.hpp"
#include "sound_refs.hpp"

namespace api {

namespace {

/// The members every strip of v6 has, in the order of the v5.1 body.
template <typename Strip>
// uses-cert: stamp GOLD AD61-3687-C909-85D1
JsonBuilder stripBody(std::string_view id, const Strip& held)
{
    JsonBuilder strip;
    strip.addText(keys::kId, id);
    strip.addNumber(keys::kLevelInDb, tenthsInDb(held.level.value()));
    strip.addBool(keys::kMuted, {held.mute == dsp::MuteState::Muted});
    strip.addText(keys::kLevel, dsp::nameOf(dsp::LevelKind::Variable));
    strip.addText(keys::kMute, dsp::nameOf(dsp::MuteKind::Ramped));
    return strip;
}

/// One input of the list.
// uses-cert: stamp GOLD B32C-9E42-C678-CF10
JsonBuilder inputBody(const SceneMixerView& view, dsp::MixerInput input,
                      const std::optional<DspVuView>& meters)
{
    JsonBuilder strip =
        stripBody(dsp::nameOf(input), view.scene.input(input));
    strip.addDecimal(keys::kMinDb,
        tenthsInDb(dsp::mixer::ChannelGainRange::kMin).value);
    strip.addDecimal(keys::kMaxDb,
        tenthsInDb(dsp::mixer::ChannelGainRange::kMax).value);
    addMeter(strip, input, meters);
    strip.addBool(keys::kAvailable,
        {view.available[static_cast<std::size_t>(input)]
         == dsp::mixer::InputAvailability::Available});
    return strip;
}

/// One output of the list.
// uses-cert: stamp GOLD 9EA9-37FA-C0B8-308F
JsonBuilder outputBody(const SceneMixerView& view, dsp::MixerOutput output)
{
    const auto& held = view.scene.output(output);
    JsonBuilder strip = stripBody(dsp::nameOf(output), held);
    strip.addText(keys::kRouting,
        words::kRoutings[static_cast<std::size_t>(held.routing)]);
    strip.addText(keys::kPower,
        words::kPowers[static_cast<std::size_t>(held.power)]);
    return strip;
}

}  // namespace

// uses-cert: stamp GOLD B9DC-51E3-B61C-2826
std::string serializeSceneMixer(
    const SceneMixerView& view, const std::optional<DspVuView>& meters)
{
    return sceneMixerBody(view, meters).str();
}

// uses-cert: stamp GOLD D5E2-C6B7-72C6-AFAB
JsonBuilder sceneMixerBody(
    const SceneMixerView& view, const std::optional<DspVuView>& meters)
{
    JsonArrayBuilder inputs;
    JsonArrayBuilder outputs;
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        inputs.addObject(
            inputBody(view, static_cast<dsp::MixerInput>(at), meters));
        outputs.addObject(
            outputBody(view, static_cast<dsp::MixerOutput>(at)));
    }
    JsonBuilder body;
    body.addText(keys::kListening, dsp::nameOf(view.listening));
    body.addBool(keys::kSum, {true});
    body.addArray(keys::kInputs, inputs);
    body.addArray(keys::kOutputs, outputs);
    body.addNumber(keys::kHeadroomDb, tenthsInDb(view.headroom.value()));
    body.addObject(keys::kScene, refBody(view.active, words::kFactoryScenes));
    return body;
}

}  // namespace api
