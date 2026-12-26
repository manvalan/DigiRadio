// uses-cert: stamp-file GOLD 69DC-74D5-430D-57EA
/// @file
/// A scene whose every stored value differs from the factory ones.
#pragma once

#include "dsp/mix_scene.hpp"
#include "record_test_constants.hpp"

namespace record_test {

/// The test scene, with that mute on every strip and that speaker level.
// uses-cert: stamp GOLD F602-94B7-6F72-698C
inline dsp::mixer::MixScene testScene(
    dsp::MuteState mute = dsp::MuteState::Passing,
    dsp::mixer::ChannelGain speaker = dsp::mixer::kUnityChannel)
{
    using namespace dsp::mixer;
    return *MixScene::make(
        {{InputStrip{kRadioGain, mute}, InputStrip{kBluetoothGain, mute},
          InputStrip{kEsp32InGain, mute}},
         {OutputStrip{speaker, mute, StereoRouting::Mono, OutputPower::On},
          OutputStrip{kToslinkGain, mute, StereoRouting::RightOnly,
                      OutputPower::On},
          OutputStrip{kEsp32OutGain, mute, StereoRouting::Swapped,
                      OutputPower::On}}});
}

}  // namespace record_test
