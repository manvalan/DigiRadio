// uses-cert: stamp-file GOLD B511-4336-E41D-02DB
/// @file
/// From the records to the sound, and from the sound to its record.

#include "dsp_ports/stored_sound.hpp"

#include <cstddef>
#include <variant>
#include <vector>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/imported_biquad.hpp"

namespace dsp_ports {

namespace {

namespace mixer = dsp::mixer;

/// Puts the stored scene in the seed.
// uses-cert: stamp GOLD 74BC-6F31-E5E6-7979
void takeScene(
    const SoundSources& sources, dsp::SoundSeed& seed)
{
    const dsp::ActiveScene scene = sources.active.state().scene;
    if (const auto* custom = std::get_if<dsp::CustomScene>(&scene)) {
        seed.scene = custom->scene();
        return;
    }
    const auto id = std::get<mixer::SceneId>(scene);
    if (const auto* factory = std::get_if<mixer::FactoryScene>(&id)) {
        seed.scene = mixer::factoryScene(*factory);
        seed.named = id;
        return;
    }
    const auto held =
        sources.scenes.load(std::get<mixer::UserSceneSlot>(id));
    if (held && *held) {
        seed.scene = **held;
        seed.named = id;
    }
}

/// Puts the stored curve in the seed.
// uses-cert: stamp GOLD D1B6-48CA-F3FF-B385
void takeCurve(const SoundSources& sources, dsp::SoundSeed& seed)
{
    const dsp::ActiveCurve curve = sources.active.state().curve;
    if (const auto* own = std::get_if<dsp::EqCurve>(&curve)) {
        seed.curve = *own;
        return;
    }
    const auto id = std::get<dsp::PresetId>(curve);
    if (const auto* factory = std::get_if<dsp::FactoryPreset>(&id)) {
        seed.curve = dsp::factoryCurve(*factory);
        seed.preset = id;
        return;
    }
    const auto held =
        sources.presets.load(std::get<dsp::UserPresetSlot>(id));
    if (held && *held) {
        seed.curve = (*held)->curve;
        seed.preset = id;
    }
}

/// The factory sound.
// uses-cert: stamp GOLD CD3B-7B92-33C2-73CF
dsp::SoundSeed factorySeed()
{
    return {mixer::factoryScene(mixer::FactoryScene::Radio), std::nullopt,
            dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
            mixer::OutputPower::Off, dsp::SourceIndex::Radio,
            {dsp::SpeakerCorrection::flat(dsp::MixerOutput::BtSpeaker),
             dsp::SpeakerCorrection::flat(dsp::MixerOutput::Toslink),
             dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32)}};
}

/// Puts the stored correction of an output in the seed, and its delay.
// uses-cert: stamp GOLD EEF6-FFD1-34DC-1D83
void takeOutput(const SoundSources& sources, dsp::MixerOutput output,
    StartSound& start)
{
    const auto held = sources.outputs.load(placeOf(output));
    if (!held || !*held) {
        return;
    }
    const dsp::OutputSettings& kept = **held;
    if (const auto words = correctionOf(output, kept.correction)) {
        start.sound.corrections.at(static_cast<std::size_t>(output)) =
            *words;
    }
    const auto delay = dsp::ToslinkDelay::make(kept.delay);
    if (output == dsp::MixerOutput::Toslink && delay) {
        start.delay = *delay;
    }
}

/// The scene the record keeps: the stored one while an input of it is kept
/// closed, else the one playing, by name or whole.
// uses-cert: stamp GOLD 136C-905F-5DA8-338A
dsp::ActiveScene sceneToKeep(const dsp::PlayingSound& playing)
{
    if (playing.withheld) {
        return playing.withheld->recorded;
    }
    if (playing.named) {
        return *playing.named;
    }
    return dsp::CustomScene::of(playing.scene);
}

}  // namespace

// uses-cert: stamp GOLD AF40-64BD-6041-B5A3
std::optional<dsp::SpeakerCorrection> correctionOf(
    dsp::MixerOutput output, const dsp::ImportedCorrection& imported)
{
    std::vector<dsp::BiquadCoeffs> stages;
    const std::size_t count = dsp::correctionStages(output).value();
    for (std::size_t at = 0; at < count; ++at) {
        const auto words = dsp::importCoeffs(imported[at]);
        if (!words) {
            return std::nullopt;
        }
        stages.push_back(*words);
    }
    const auto made = dsp::SpeakerCorrection::make(output, stages);
    return made ? std::optional{*made} : std::nullopt;
}

// uses-cert: stamp GOLD 4619-0669-FC0E-C0E9
StartSound startSound(const SoundSources& sources)
{
    StartSound start{factorySeed(), std::nullopt};
    start.sound.source = sources.source;
    // Every record the user wrote is read now, so that health can tell the
    // ones that could not be.
    sources.scenes.survey();
    sources.presets.survey();
    sources.outputs.survey();
    takeScene(sources, start.sound);
    takeCurve(sources, start.sound);
    start.sound.optical = sources.active.state().optical;
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        takeOutput(sources, static_cast<dsp::MixerOutput>(at), start);
    }
    return start;
}

// uses-cert: stamp GOLD 4A1C-2665-84BC-C528
dsp::ActiveSoundState activeStateOf(const dsp::PlayingSound& playing)
{
    const dsp::ActiveScene scene = sceneToKeep(playing);
    const dsp::ActiveCurve curve = playing.preset
        ? dsp::ActiveCurve{*playing.preset}
        : dsp::ActiveCurve{playing.curve};
    return {scene, curve, playing.optical.wanted};
}

}  // namespace dsp_ports
