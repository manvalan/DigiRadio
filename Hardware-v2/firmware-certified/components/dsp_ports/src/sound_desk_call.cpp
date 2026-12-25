// uses-cert: stamp-file GOLD B26E-2496-2EB2-BA14
/// @file
/// One command to the desk, from the check to the refusal.

#include "dsp_ports/sound_desk_call.hpp"

#include <utility>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD F524-6591-44E2-5DAE
Answer readyOf(const DeskLink& link)
{
    const dsp::DspState state = link.snapshot.latest().state;
    if (state == dsp::DspState::AnalogOff) {
        return std::unexpected(api::SoundRefusal::AnalogOff);
    }
    if (state != dsp::DspState::Running || !link.snapshot.sound()) {
        return std::unexpected(api::SoundRefusal::Busy);
    }
    return {};
}

// uses-cert: stamp GOLD C4FB-0F89-6D7E-53A2
dsp::PlayingSound playingOf(const DeskLink& link)
{
    if (const auto playing = link.snapshot.sound()) {
        return *playing;
    }
    namespace mixer = dsp::mixer;
    return {mixer::factoryScene(mixer::FactoryScene::Radio),
            mixer::SceneId{mixer::FactoryScene::Radio},
            dsp::MixerInput::Radio,
            dsp::factoryCurve(dsp::FactoryPreset::Neutral),
            dsp::PresetId{dsp::FactoryPreset::Neutral},
            mixer::OutputPower::Off};
}

// uses-cert: stamp GOLD 6A84-5A50-4E1F-4300
api::SoundRefusal soundRefusalFor(dsp::DspError cause)
{
    if (cause == dsp::DspError::NotPowered) {
        return api::SoundRefusal::AnalogOff;
    }
    if (cause == dsp::DspError::BadArgument) {
        return api::SoundRefusal::OutOfRange;
    }
    const api::PortFailure failure = portFailureOf(cause);
    if (const auto held = api::soundRefusalOf(failure)) {
        return *held;
    }
    if (cause == dsp::DspError::Busy) {
        return api::SoundRefusal::Busy;
    }
    return api::SoundRefusal::WriteFailed;
}

// uses-cert: stamp GOLD 4A81-CDA5-9250-8E5F
Answer sendToDesk(const DeskLink& link, dsp::AudioCommand command,
    std::chrono::milliseconds timeout)
{
    return carryOut(link.mailbox, std::move(command), timeout)
        .transform_error(soundRefusalFor);
}

}  // namespace dsp_ports
