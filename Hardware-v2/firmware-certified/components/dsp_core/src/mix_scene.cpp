// uses-cert: stamp-file GOLD 12C3-C2C2-1097-9687
/// @file
/// The rule of a scene and its copies.

#include "dsp/mix_scene.hpp"

#include <algorithm>
#include <utility>

namespace dsp::mixer {

namespace {

/// Whether that output may hold that strip.
// uses-cert: stamp GOLD FC16-A783-45A4-FD22
bool powerAllowed(MixerOutput output, const OutputStrip& strip)
{
    return output == MixerOutput::Toslink || strip.power == OutputPower::On;
}

/// Whether every output keeps the power it must have.
// uses-cert: stamp GOLD 0E3A-088F-5272-38C2
bool powersAllowed(const MixSceneParts& parts)
{
    return std::ranges::all_of(
        std::array{MixerOutput::BtSpeaker, MixerOutput::Toslink,
                   MixerOutput::Esp32},
        [&parts](MixerOutput output) {
            return powerAllowed(output,
                                parts.outputs[std::to_underlying(output)]);
        });
}

/// Whether the input is heard.
// uses-cert: stamp GOLD 813E-0E73-D8BD-5E97
bool isOpen(const InputStrip& strip)
{
    return strip.mute == MuteState::Passing && !isClosed(strip.level);
}

}  // namespace

// uses-cert: stamp GOLD 7D86-CC66-E0D2-A9B1
std::expected<MixScene, SceneError> MixScene::make(const MixSceneParts& parts)
{
    if (!powersAllowed(parts)) {
        return std::unexpected(SceneError::OutputAlwaysOn);
    }
    return MixScene{parts};
}

// uses-cert: stamp GOLD 6530-936E-4A4D-1A6F
const InputStrip& MixScene::input(MixerInput input) const
{
    return parts_.inputs[std::to_underlying(input)];
}

// uses-cert: stamp GOLD 2979-5AA6-8871-B220
const OutputStrip& MixScene::output(MixerOutput output) const
{
    return parts_.outputs[std::to_underlying(output)];
}

// uses-cert: stamp GOLD 74AF-E98D-8CDB-C578
MixScene MixScene::withInput(MixerInput input, const InputStrip& strip) const
{
    MixSceneParts parts = parts_;
    parts.inputs[std::to_underlying(input)] = strip;
    return MixScene{parts};
}

// uses-cert: stamp GOLD B219-E639-C3C7-FCFA
std::expected<MixScene, SceneError> MixScene::withOutput(
    MixerOutput output, const OutputStrip& strip) const
{
    MixSceneParts parts = parts_;
    parts.outputs[std::to_underlying(output)] = strip;
    return make(parts);
}

// uses-cert: stamp GOLD 4E82-8E25-5C05-4203
OpenInputCount MixScene::openInputs() const
{
    const auto open = std::ranges::count_if(parts_.inputs, isOpen);
    return *OpenInputCount::make(static_cast<std::uint8_t>(open));
}

}  // namespace dsp::mixer
