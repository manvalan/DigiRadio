// uses-cert: stamp-file GOLD 85D4-BFD8-9C0F-9F07
/// @file
/// The desk of the scenes of the benches, with a speaker and a power that
/// take anything.
#pragma once

#include <optional>
#include <vector>

#include "dsp/scene_desk.hpp"

namespace dsp::test {

/// The speaker's volume, taken without a chip.
// uses-cert: stamp GOLD AFCF-ED86-1C58-150F
class SilentSpeaker : public dsp::mixer::ISpeakerLevel {
public:
    /// Takes any volume.
    // uses-cert: stamp GOLD 1310-B278-798B-1FD5
    std::expected<void, dsp::DspError> set(core::VolumeLevel /*level*/)
        override
    {
        return {};
    }
};

/// The power of the outputs, taken without a chip.
// uses-cert: stamp GOLD C826-16E3-8592-B77F
class SilentPower : public dsp::mixer::IOutputPowerSwitch {
public:
    /// Takes any power.
    // uses-cert: stamp GOLD 61DC-6EE6-9F64-0949
    std::expected<void, dsp::DspError> set(dsp::MixerOutput /*output*/,
        dsp::mixer::OutputPower power) override
    {
        asked.push_back(power);
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return real != nullptr ? real->set(dsp::MixerOutput::Toslink, power)
                               : std::expected<void, dsp::DspError>{};
    }

    /// Every power asked, in order.
    std::vector<dsp::mixer::OutputPower> asked;
    /// When set, the switch refuses with it.
    std::optional<dsp::DspError> refusal;
    /// When set, what really switches.
    dsp::mixer::IOutputPowerSwitch* real = nullptr;
};

/// What the desk of the scenes of a bench stands on.
// uses-cert: stamp GOLD 4EB3-AC28-4DD5-CE22
struct MixingPorts {
    dsp::SafeloadWriter& safeload;
    dsp::IAdauBus& bus;
    dsp::IDspDelay& delay;
    dsp::ListeningDesk& desk;
    dsp::FeatureApplier& features;
    dsp::mixer::EqBankSwitch& banks;
    dsp::mixer::InputStripWriter& inputs;
};

/// The desk of the scenes over the equalizer and the input desk.
// uses-cert: stamp GOLD 0EDF-52D8-FEAC-3ED7
struct MixingBench {
    /// Over the parts of the sound.
    // uses-cert: stamp GOLD B4E0-B86E-6C97-3D14
    explicit MixingBench(const MixingPorts& on)
        : outputs({on.safeload, on.delay, speaker}),
          corrections({on.safeload, on.bus, outputs}),
          scenes({on.desk, on.features, on.banks,
                  {on.inputs, outputs, power}, corrections}) {}

    /// Owner of the speaker volume.
    SilentSpeaker speaker;
    /// Power of the outputs.
    SilentPower power;
    /// Writer of the output strips.
    dsp::mixer::OutputStripWriter outputs;
    /// Writer of the corrections.
    dsp::mixer::SpeakerCorrectionWriter corrections;
    /// The desk of the scenes.
    dsp::mixer::SceneDesk scenes;
};

}  // namespace dsp::test
