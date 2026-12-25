// uses-cert: stamp-file GOLD 15C2-47E6-338A-6E58
/// @file
/// Host tests of the sound read at start-up and of the record kept of it.

#include <gtest/gtest.h>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports/active_sound_keeper.hpp"
#include "dsp_ports/stored_sound.hpp"
#include "instant_at.hpp"
#include "dsp_ports/sound_store_constants.hpp"
#include "services/fake_key_value_store.hpp"
#include "sound_store_test_constants.hpp"

namespace {

using namespace sound_store_test;
using dsp::MixerOutput;
using dsp::SourceIndex;
using dsp::mixer::FactoryScene;
using dsp::mixer::OutputPower;
using test_time::at;

/// The records over one fake store, the active one loaded.
// uses-cert: stamp GOLD E250-1295-D2F4-AAD2
struct Records {
    // uses-cert: stamp GOLD B263-2FB8-6033-FBB8
    Records() { active.load(); }

    // uses-cert: stamp GOLD CE50-393B-CD29-6662
    dsp_ports::StartSound read()
    {
        return dsp_ports::startSound(
            {active, scenes, presets, outputs, SourceIndex::Bluetooth});
    }

    station_test::FakeKeyValueStore store;
    dsp_ports::ActiveSoundStore active{store};
    dsp_ports::MixSceneStore scenes{store};
    dsp_ports::EqPresetStore presets{store};
    dsp_ports::OutputSettingsStore outputs{store};
};

/// What a factory sound plays.
// uses-cert: stamp GOLD 2A29-3B44-680E-A787
dsp::PlayingSound factoryPlaying()
{
    return {dsp::mixer::factoryScene(FactoryScene::Bluetooth),
        dsp::mixer::SceneId{FactoryScene::Bluetooth},
        dsp::MixerInput::Bluetooth,
        dsp::factoryCurve(dsp::FactoryPreset::Rock),
        dsp::PresetId{dsp::FactoryPreset::Rock}, OutputPower::On};
}

}  // namespace

// uses-cert: stamp GOLD C7F3-5545-1806-E076
TEST(StoredSound, WithoutRecordsItIsTheFactorySoundOfTheSavedSource)
{
    Records records;
    const auto start = records.read();
    EXPECT_EQ(start.sound.scene,
        dsp::mixer::factoryScene(FactoryScene::Radio));
    EXPECT_EQ(start.sound.source, SourceIndex::Bluetooth);
    EXPECT_EQ(start.sound.optical, OutputPower::Off);
    EXPECT_FALSE(start.delay.has_value());
}

// uses-cert: stamp GOLD AD3F-AA5C-90B1-C69E
TEST(StoredSound, TheKeptStateComesBackByItsNames)
{
    Records records;
    ASSERT_TRUE(records.active.take(
        dsp_ports::activeStateOf(factoryPlaying()), at(kStart)));
    const auto start = records.read();
    EXPECT_EQ(start.sound.scene,
        dsp::mixer::factoryScene(FactoryScene::Bluetooth));
    EXPECT_EQ(start.sound.curve,
        dsp::factoryCurve(dsp::FactoryPreset::Rock));
    EXPECT_EQ(start.sound.optical, OutputPower::On);
}

// uses-cert: stamp GOLD 9B61-9E7F-C7A3-3259
TEST(ActiveSoundKeeper, KeepsNothingBeforeTheSoundIsPublished)
{
    Records records;
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{snapshot, records.active};
    keeper.tick(at(kStart));
    EXPECT_EQ(records.store.state().writes, 0);
}

// uses-cert: stamp GOLD B4F0-F609-7916-E3F9
TEST(ActiveSoundKeeper, WritesThePublishedSoundOnceItIsQuiet)
{
    Records records;
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{snapshot, records.active};
    snapshot.publishSound(factoryPlaying());
    keeper.tick(at(kStart));
    EXPECT_EQ(records.store.state().writes, 0);
    keeper.tick(at(kStart) + dsp_ports::kActiveSoundWriteDelay);
    EXPECT_EQ(records.store.state().writes, 1);
}

// uses-cert: stamp GOLD F433-6B96-6B7E-3832
TEST(ActiveSoundKeeper, ShowsHowTheRecordWasLoadedAndWritten)
{
    Records records;
    dsp::AudioSnapshot snapshot;
    const dsp_ports::ActiveSoundKeeper keeper{snapshot, records.active};
    EXPECT_EQ(keeper.name().text(), "sound");
    ASSERT_TRUE(keeper.renderValue().has_value());
}
