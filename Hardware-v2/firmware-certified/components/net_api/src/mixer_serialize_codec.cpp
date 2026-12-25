// uses-cert: stamp-file GOLD 01DD-C574-62A7-F540
/// @file
/// The mixer as the app reads it.

#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/mixer_codec.hpp"
#include "api/mixer_keys.hpp"
#include "dsp/mixer_names.hpp"
#include "mixer_json.hpp"

namespace api {

namespace {

/// The members every strip starts with.
// uses-cert: stamp GOLD DCCF-D8E0-5E58-637B
JsonBuilder stripBody(std::string_view id, core::Level<core::ddB> level)
{
    JsonBuilder strip;
    strip.addText(keys::kId, id);
    strip.addNumber(keys::kLevelInDb, tenthsInDb(level));
    return strip;
}

/// Adds whether it is muted.
// uses-cert: stamp GOLD B620-7A20-FD8A-4769
void addMuted(JsonBuilder& strip, dsp::MuteState mute)
{
    strip.addBool(keys::kMuted, {mute == dsp::MuteState::Muted});
}

/// Adds what the strip lets be done.
// uses-cert: stamp GOLD 027B-3186-B0C0-6D66
void addKinds(JsonBuilder& strip, const dsp::StripCapability& capability)
{
    strip.addText(keys::kLevel, dsp::nameOf(capability.level));
    strip.addText(keys::kMute, dsp::nameOf(capability.mute));
}

/// One input of the list.
// uses-cert: stamp GOLD B7B6-1F07-2C34-3482
JsonBuilder inputBody(const MixerView& view, dsp::MixerInput input,
                      const std::optional<DspVuView>& meters)
{
    const auto& capability =
        view.capabilities.inputs[static_cast<std::size_t>(input)];
    const dsp::InputStrip& held = view.state.input(input);
    JsonBuilder strip = stripBody(dsp::nameOf(input), held.level.value());
    addMuted(strip, held.mute);
    addKinds(strip, capability);
    strip.addDecimal(keys::kMinDb, tenthsInDb(capability.span.lowest).value);
    strip.addDecimal(keys::kMaxDb, tenthsInDb(capability.span.highest).value);
    addMeter(strip, input, meters);
    return strip;
}

/// One output of the list.
// uses-cert: stamp GOLD 1E91-A1FF-12A8-D9D3
JsonBuilder outputBody(const MixerView& view, dsp::MixerOutput output)
{
    const auto& capability =
        view.capabilities.outputs[static_cast<std::size_t>(output)];
    const dsp::OutputStrip& held = view.state.output(output);
    JsonBuilder strip = stripBody(dsp::nameOf(output), held.level.value());
    if (capability.mute != dsp::MuteKind::Unavailable) {
        addMuted(strip, held.mute);
    }
    addKinds(strip, capability);
    return strip;
}

}  // namespace

// uses-cert: stamp GOLD E528-4316-7C31-1F88
std::string serializeMixer(
    const MixerView& view, const std::optional<DspVuView>& meters)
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
    body.addText(keys::kListening, dsp::nameOf(view.state.listening()));
    body.addBool(keys::kSum, {view.capabilities.sum == dsp::SumKind::Sum});
    body.addArray(keys::kInputs, inputs);
    body.addArray(keys::kOutputs, outputs);
    return body.str();
}

}  // namespace api
