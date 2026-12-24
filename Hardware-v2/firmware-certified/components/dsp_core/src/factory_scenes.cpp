// uses-cert: stamp-file GOLD 34B1-8C47-4455-19F4
/// @file
/// The factory scenes, built from a silent one.

#include "dsp/factory_scenes.hpp"

namespace dsp::mixer {

namespace {

constexpr InputStrip kShutInput{kClosedChannel, MuteState::Passing};
constexpr InputStrip kOpenInput{kUnityChannel, MuteState::Passing};
constexpr OutputStrip kFactoryOutput{kUnityChannel, MuteState::Passing,
                                     StereoRouting::Stereo, OutputPower::On};
constexpr OutputStrip kFactoryOptical{kUnityChannel, MuteState::Passing,
                                      StereoRouting::Stereo, OutputPower::Off};

/// Every input closed; the outputs as the factory leaves them.
// uses-cert: stamp GOLD B546-1B7F-F0D9-6340
MixScene silentScene()
{
    const MixScene powered = *MixScene::make(
        {{kShutInput, kShutInput, kShutInput},
         {kFactoryOutput, kFactoryOutput, kFactoryOutput}});
    return *powered.withOutput(MixerOutput::Toslink, kFactoryOptical);
}

/// The silent scene with one input open.
// uses-cert: stamp GOLD E5CD-8A31-8806-FF17
MixScene playing(MixerInput input)
{
    return silentScene().withInput(input, kOpenInput);
}

}  // namespace

// uses-cert: stamp GOLD 6084-E175-8B7D-5B49
MixScene factoryScene(FactoryScene which)
{
    switch (which) {
        case FactoryScene::Bluetooth:
            return playing(MixerInput::Bluetooth);
        case FactoryScene::WebRadio:
            return playing(MixerInput::Esp32);
        case FactoryScene::RadioPlusPhone:
            return playing(MixerInput::Radio)
                .withInput(MixerInput::Bluetooth, kOpenInput);
        case FactoryScene::Radio:
            break;
    }
    return playing(MixerInput::Radio);
}

}  // namespace dsp::mixer
