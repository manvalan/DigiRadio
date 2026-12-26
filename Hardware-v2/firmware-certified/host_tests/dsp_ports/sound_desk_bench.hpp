// uses-cert: stamp-file GOLD EC66-5420-E1B3-5A9A
/// @file
/// The ports of the v6 sound over a published status, a speaker and flash.
#pragma once

#include <vector>

#include "dsp_ports/equalizer_adapter.hpp"
#include "dsp_ports/outputs_adapter.hpp"
#include "dsp/mixer_capabilities_constants.hpp"
#include "dsp_ports/scene_mixer_adapter.hpp"
#include "dsp_ports/selectable_inputs.hpp"
#include "services/fake_key_value_store.hpp"
#include "sound_desk_test_constants.hpp"

namespace dsp_ports::test {

/// A speaker whose level is the volume it was last given.
// uses-cert: stamp GOLD 90F8-83FE-0D1E-4ECF
class FakeSpeaker final : public api::IMixer {
public:
    // uses-cert: stamp GOLD 9B60-373D-C094-AA62
    api::MixerView view() const override
    {
        const dsp::InputStrip input{
            *core::TrimGain::make(dsp::kFixedOutputLevel),
            dsp::MuteState::Passing};
        const dsp::OutputStrip line{
            *core::VolumeLevel::make(dsp::kFixedOutputLevel),
            dsp::MuteState::Passing};
        const dsp::OutputStrip speaker{
            *core::VolumeLevel::make(level), dsp::MuteState::Passing};
        const dsp::MixerStateParts parts{{input, input, input},
            {speaker, line, line}, dsp::MixerInput::Radio};
        return {*dsp::MixerState::make(parts, dsp::kProgramV51Mixer),
                dsp::kProgramV51Mixer};
    }

    // uses-cert: stamp GOLD 6DBB-40F6-8A10-14A5
    std::expected<void, dsp::MixerRefusal> apply(
        std::span<const dsp::MixerChange> changes) override
    {
        if (refusal) {
            return std::unexpected(*refusal);
        }
        for (const dsp::MixerChange& change : changes) {
            level = std::get<dsp::mixer::SetOutputLevel>(change).level;
            asked.push_back(level);
        }
        return {};
    }

    /// The level it shows.
    core::Level<core::ddB> level = kShownVolume;
    /// Every level it was asked.
    std::vector<core::Level<core::ddB>> asked;
    /// Set to have it refuse.
    std::optional<dsp::MixerRefusal> refusal;
};

/// The task's side of the ports and the flash of their records.
// uses-cert: stamp GOLD 21EC-A846-A06B-A0D2
struct DeskSide {
    /// Commands the adapters queue.
    dsp::AudioMailbox mailbox;
    /// What they read.
    dsp::AudioSnapshot snapshot;
    /// Both, as the adapters take them.
    DeskLink link{mailbox, snapshot};
    /// Where the records are.
    station_test::FakeKeyValueStore flash;
};

/// The records of the adapters.
// uses-cert: stamp GOLD 621C-A4A6-E56B-27BA
struct DeskRecords {
    /// Scenes of the user.
    MixSceneStore scenes;
    /// Presets of the user.
    EqPresetStore presets;
    /// What the outputs keep.
    OutputSettingsStore settings;
};

/// The three adapters and everything they reach.
// uses-cert: stamp GOLD 960D-483C-3AF3-DC5D
struct SoundDeskBench {
    /// Publishes a running chip that plays the factory sound.
    // uses-cert: stamp GOLD C04D-B01D-C67F-5F7C
    void run()
    {
        side.snapshot.publish({.state = dsp::DspState::Running});
        side.snapshot.publishSound(playingOf(side.link));
    }

    /// Mailbox, status and flash.
    DeskSide side;
    /// The volume.
    FakeSpeaker speaker;
    /// The records over the flash.
    DeskRecords records{MixSceneStore{side.flash},
        EqPresetStore{side.flash}, OutputSettingsStore{side.flash}};
    /// The inputs as the product allows them.
    SelectableInputs inputs{svc::kRoleSelectability};
    /// The mixer under test.
    SceneMixerAdapter mixer{{side.link, speaker, records.scenes, inputs}};
    /// The equalizer under test.
    EqualizerAdapter equalizer{side.link, records.presets};
    /// The outputs under test.
    OutputsAdapter outputs{side.link, records.settings};
};

}  // namespace dsp_ports::test
