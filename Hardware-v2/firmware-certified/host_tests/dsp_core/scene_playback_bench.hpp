// uses-cert: stamp-file GOLD 4275-8BDD-F9B8-283D
/// @file
/// A chip that plays the radio scene, the move to another and the playback
/// that carries it out.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "chip_scene.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/scene_playback.hpp"
#include "dsp/scene_transition.hpp"
#include "mix_desk_test_constants.hpp"
#include "mixing_bench.hpp"

namespace dsp::test {

namespace scene = dsp::mixer::scene;
using dsp::mixer::MixScene;

/// The radio scene, which plays first.
// uses-cert: stamp GOLD 7733-F0E3-E895-3C59
inline MixScene before()
{
    return dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
}

/// Radio closed, Bluetooth open, the ESP32 output lower and muted.
// uses-cert: stamp GOLD C772-C70A-7290-1CD4
inline MixScene after()
{
    const MixScene phone =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Bluetooth);
    auto line = phone.output(MixerOutput::Esp32);
    line.level = stripGain(kMixLoweredLevel);
    line.mute = dsp::MuteState::Muted;
    return *phone.withOutput(MixerOutput::Esp32, line);
}

/// A chip playing the radio scene, and the playback over it.
// uses-cert: stamp GOLD 56EC-E982-7680-7B91
struct PlaybackBench {
        // uses-cert: stamp GOLD AF0D-FD3D-5B3E-9DB5
        PlaybackBench() { preload(chip.bus, before()); }

    /// Plays the move to the new scene.
        // uses-cert: stamp GOLD F7DD-5C9E-5586-270C
        std::expected<void, dsp::DspError> play()
    {
        const auto flat = dsp::mixer::EqBoost::fixed(dsp::mixer::kUnityLevel);
        const auto steps = scene::transition(before(), after(), flat);
        return playback.play({playing, steps, flat});
    }

    /// Transfers so far.
        // uses-cert: stamp GOLD 9579-5A60-4E68-6D82
        std::size_t transfers() const
    {
        return chip.logged("bus.write") + chip.logged("bus.read");
    }

    StripChip chip;
    SilentSpeaker speaker;
    SilentPower power;
    dsp::mixer::InputStripWriter inputs{chip.safeload, chip.delay};
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    scene::ScenePlayback playback{{inputs, outputs, power}};
    MixScene playing = before();
};

/// The words of those gains, given in tenths of a dB, in order.
// uses-cert: stamp GOLD 4115-5205-E5AD-BF4F
inline std::vector<std::int32_t> wordsAtTenths(
    std::span<const std::int32_t> gains)
{
    std::vector<std::int32_t> words;
    for (const std::int32_t tenths : gains) {
        words.push_back(wordAt(core::Level<core::ddB>{tenths}));
    }
    return words;
}

}  // namespace dsp::test
