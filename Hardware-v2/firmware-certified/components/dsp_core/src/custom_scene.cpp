// uses-cert: stamp-file GOLD 3A8A-4DC3-BC2E-CE73
/// @file
/// What a scene without a name keeps of the playing strips.

#include "dsp/custom_scene.hpp"

#include <utility>

namespace dsp {

// uses-cert: stamp GOLD 9F02-86FE-2473-4F42
CustomScene CustomScene::of(const mixer::MixScene& playing)
{
    mixer::MixSceneParts parts = playing.parts();
    for (mixer::InputStrip& input : parts.inputs) {
        input.mute = MuteState::Passing;
    }
    for (mixer::OutputStrip& output : parts.outputs) {
        output.mute = MuteState::Passing;
    }
    parts.outputs[std::to_underlying(MixerOutput::BtSpeaker)].level =
        mixer::kUnityChannel;
    parts.outputs[std::to_underlying(MixerOutput::Toslink)].power =
        mixer::OutputPower::Off;
    // Only the optical output was switched off, which a scene allows.
    return CustomScene(*mixer::MixScene::make(parts));
}

}  // namespace dsp
