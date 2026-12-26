// uses-cert: stamp-file GOLD 9046-927A-87A6-E901
/// @file
/// The mixer as the app reads it.

#include <cstddef>
#include <tuple>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/mixer_codec.hpp"
#include "api/mixer_keys.hpp"
#include "dsp/mixer_names.hpp"
#include "mixer_json.hpp"

namespace api {

namespace {

// serializeMixer walks both lists with the one count, and indexes the
// strips and the meters by the value of the enum.
static_assert(std::tuple_size_v<decltype(dsp::MixerCapabilities::inputs)> ==
                  dsp::kMixerStripCount &&
              std::tuple_size_v<decltype(dsp::MixerCapabilities::outputs)> ==
                  dsp::kMixerStripCount,
              "as many inputs as outputs, and as the count walked");
static_assert(static_cast<std::size_t>(dsp::MixerInput::Radio) == 0 &&
              static_cast<std::size_t>(dsp::MixerInput::Bluetooth) == 1 &&
              static_cast<std::size_t>(dsp::MixerInput::Esp32) == 2 &&
              dsp::kMixerStripCount ==
                  static_cast<std::size_t>(dsp::MixerInput::Esp32) + 1,
              "the meters of the inputs are listed radio, Bluetooth, ESP32");
static_assert(static_cast<std::size_t>(dsp::MixerOutput::BtSpeaker) == 0 &&
              static_cast<std::size_t>(dsp::MixerOutput::Toslink) == 1 &&
              static_cast<std::size_t>(dsp::MixerOutput::Esp32) == 2 &&
              dsp::kMixerStripCount ==
                  static_cast<std::size_t>(dsp::MixerOutput::Esp32) + 1,
              "the outputs are 0 to the count walked");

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

// uses-cert: stamp GOLD 232E-07B6-3A4A-ED5C
std::string serializeMixer(
    const MixerView& view, const std::optional<DspVuView>& meters)
{
    return mixerBody(view, meters).str();
}

// uses-cert: stamp GOLD B1D2-F74E-D6B3-D920
JsonBuilder mixerBody(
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
    return body;
}

}  // namespace api
