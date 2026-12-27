// uses-cert: stamp-file GOLD D7E6-D524-A1D6-D614
/// @file
/// Host tests of the sound read at start-up and of the record kept of it.

#include <gtest/gtest.h>

#include "dsp/active_sound_record.hpp"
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
// uses-cert: stamp GOLD 7C1E-631F-11AE-4A68
struct Records {
    // uses-cert: stamp GOLD B263-2FB8-6033-FBB8
    Records() { active.load(); }

    // uses-cert: stamp GOLD A3DC-AF06-28CE-B677
    dsp_ports::StartSound read()
    {
        return dsp_ports::startSound(
            {active, records.scenes, records.presets, records.outputs,
             SourceIndex::Bluetooth});
    }

    station_test::FakeKeyValueStore store;
    dsp_ports::ActiveSoundStore active{store};
    dsp_ports::SoundRecords records{store};
};

/// What a factory sound plays.
// uses-cert: stamp GOLD 5FE5-F8C8-7077-B272
dsp::PlayingSound factoryPlaying()
{
    return {dsp::mixer::factoryScene(FactoryScene::Bluetooth),
        dsp::mixer::SceneId{FactoryScene::Bluetooth},
        dsp::MixerInput::Bluetooth,
        dsp::factoryCurve(dsp::FactoryPreset::Rock),
        dsp::PresetId{dsp::FactoryPreset::Rock}, {OutputPower::On}};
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

// uses-cert: stamp GOLD 9827-AC40-5691-D241
TEST(ActiveSoundKeeper, KeepsNothingBeforeTheSoundIsPublished)
{
    Records records;
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{
        snapshot, records.active, records.records};
    keeper.tick(at(kStart));
    EXPECT_EQ(records.store.state().writes, 0);
}

// uses-cert: stamp GOLD C8EF-60C9-19BD-F01B
TEST(ActiveSoundKeeper, WritesThePublishedSoundOnceItIsQuiet)
{
    Records records;
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{
        snapshot, records.active, records.records};
    snapshot.publishSound(factoryPlaying());
    keeper.tick(at(kStart));
    EXPECT_EQ(records.store.state().writes, 0);
    keeper.tick(at(kStart) + dsp_ports::kActiveSoundWriteDelay);
    EXPECT_EQ(records.store.state().writes, 1);
}

// uses-cert: stamp GOLD 32BB-F9F0-8A87-6901
TEST(ActiveSoundKeeper, ShowsHowTheRecordWasLoadedAndWritten)
{
    Records records;
    dsp::AudioSnapshot snapshot;
    const dsp_ports::ActiveSoundKeeper keeper{
        snapshot, records.active, records.records};
    EXPECT_EQ(keeper.name().text(), "sound");
    ASSERT_TRUE(keeper.renderValue().has_value());
}

namespace {

/// Whether the health part of the sound says that of the user's records.
// uses-cert: stamp GOLD D646-C5D4-0314-6677
bool recordsSay(Records& records, std::string_view word)
{
    const dsp::AudioSnapshot snapshot;
    const dsp_ports::ActiveSoundKeeper keeper{
        snapshot, records.active, records.records};
    const auto value = keeper.renderValue();
    return value && value->text().find(std::string{R"("records":")"}
        + std::string{word} + '"') != std::string_view::npos;
}

/// Bytes that are no record, under that key, then read at start-up.
// uses-cert: stamp GOLD 7697-7671-A8B3-9F8B
void spoil(Records& records, svc::StoreKey key)
{
    records.store.state().values[key] = {kStrayByte};
    static_cast<void>(records.read());
}

}  // namespace

// uses-cert: stamp GOLD 567F-F718-FAE3-1909
TEST(SoundRecords, WithNothingSavedTheyAreOk)
{
    Records records;
    static_cast<void>(records.read());
    EXPECT_TRUE(recordsSay(records, "ok"));
}

/// What a corrupt record held is unknown: the optical output is not wished.
// uses-cert: stamp GOLD 87E8-3429-3B89-47F0
TEST(StoredSound, ACorruptActiveRecordGivesNoOpticalWish)
{
    Records records;
    spoil(records, svc::StoreKey::ActiveSound);
    records.active.load();
    EXPECT_EQ(records.active.status().load,
              dsp_ports::StoredCondition::Corrupt);
    EXPECT_EQ(records.read().sound.optical, OutputPower::Off);
}

// uses-cert: stamp GOLD 9DD5-CBE0-E8FF-A762
TEST(SoundRecords, ACorruptSceneIsDeclaredUntilItIsSavedAgain)
{
    Records records;
    spoil(records, dsp_ports::kMixSceneKeys.back());
    EXPECT_TRUE(recordsSay(records, "corrupt"));
    const auto slot = dsp::mixer::UserSceneSlot::make(kOtherSceneSlot);
    ASSERT_TRUE(records.records.scenes.save(
        *slot, dsp::mixer::factoryScene(FactoryScene::Radio)));
    EXPECT_TRUE(recordsSay(records, "ok"));
}

// uses-cert: stamp GOLD 9EF9-AAD3-075F-CC5F
TEST(SoundRecords, ACorruptPresetIsDeclaredUntilItIsSavedAgain)
{
    Records records;
    spoil(records, dsp_ports::kEqPresetKeys.back());
    EXPECT_TRUE(recordsSay(records, "corrupt"));
    const auto slot = dsp::UserPresetSlot::make(kOtherPresetSlot);
    ASSERT_TRUE(records.records.presets.save(*slot,
        {*dsp::PresetName::make("x"),
         dsp::factoryCurve(dsp::FactoryPreset::Rock)}));
    EXPECT_TRUE(recordsSay(records, "ok"));
}

// uses-cert: stamp GOLD C534-FAA8-0BC4-E501
TEST(SoundRecords, ACorruptOutputRecordIsDeclaredUntilItIsSavedAgain)
{
    Records records;
    spoil(records, dsp_ports::kOutputKeys.back());
    EXPECT_TRUE(recordsSay(records, "corrupt"));
    ASSERT_TRUE(records.records.outputs.save(
        dsp_ports::placeOf(MixerOutput::Esp32), dsp::flatOutputSettings()));
    EXPECT_TRUE(recordsSay(records, "ok"));
}

// uses-cert: stamp GOLD 9875-4CBC-5464-5D1C
TEST(SoundRecords, AnUnreadableRecordIsDeclared)
{
    Records records;
    records.store.state().readFailure = svc::StoreError::ReadFailed;
    static_cast<void>(records.read());
    EXPECT_TRUE(recordsSay(records, "read_failed"));
}

namespace {

/// A keeper over a record of the Rock preset that cannot be read at
/// start-up.
// uses-cert: stamp GOLD CD4E-9B15-D913-8435
struct UnreadRecord {
    // uses-cert: stamp GOLD E911-9431-F624-72E5
    UnreadRecord()
    {
        records.store.state().values[svc::StoreKey::ActiveSound] = saved;
        records.store.state().readFailure = svc::StoreError::ReadFailed;
        records.active.load();
    }

    /// The store reads again, and the keeper has loaded from it.
    // uses-cert: stamp GOLD 9070-739B-26AD-CC28
    void recover()
    {
        records.store.state().readFailure.reset();
        keeper.tick(at(kReloadDue));
    }

    /// The keeper has been quiet long enough after that instant.
    // uses-cert: stamp GOLD A614-8555-2E39-93FB
    void settle()
    {
        keeper.tick(at(kLater));
        keeper.tick(at(kMuchLater));
    }

    Records records;
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{
        snapshot, records.active, records.records};
    std::vector<std::uint8_t> saved = dsp::ActiveSoundRecord::encode(
        {dsp::mixer::FactoryScene::WebRadio, dsp::FactoryPreset::Jazz,
         OutputPower::Off});
};

}  // namespace

// uses-cert: stamp GOLD 87EC-6DE6-7E92-21D5
TEST(ActiveSoundKeeper, TheSoundHeardWhileUnreadNeverReplacesTheRecord)
{
    UnreadRecord bench;
    bench.snapshot.publishSound(factoryPlaying());
    bench.keeper.tick(at(kStart));
    bench.recover();
    bench.settle();
    EXPECT_EQ(bench.records.store.state().writes, 0);
    EXPECT_EQ(bench.records.store.state().values[svc::StoreKey::ActiveSound],
              bench.saved);
}

// uses-cert: stamp GOLD 85A2-2000-3BBE-D161
TEST(ActiveSoundKeeper, ASoundPublishedAfterTheRecoveryDoesNotReplaceIt)
{
    UnreadRecord bench;
    bench.keeper.tick(at(kStart));
    bench.recover();
    bench.snapshot.publishSound(factoryPlaying());
    bench.settle();
    EXPECT_EQ(bench.records.store.state().writes, 0);
}

// uses-cert: stamp GOLD 17BE-9EEE-6436-8ED8
TEST(ActiveSoundKeeper, AChangeAfterTheRecoveryIsSaved)
{
    UnreadRecord bench;
    bench.snapshot.publishSound(factoryPlaying());
    bench.keeper.tick(at(kStart));
    bench.recover();
    auto changed = factoryPlaying();
    changed.optical.wanted = OutputPower::Off;
    bench.snapshot.publishSound(changed);
    bench.settle();
    EXPECT_EQ(bench.records.store.state().writes, 1);
}

// uses-cert: stamp GOLD 8B89-BD24-6DF4-5C97
TEST(ActiveSoundKeeper, ARecordFoundEmptyAfterTheRecoveryIsWritten)
{
    UnreadRecord bench;
    bench.snapshot.publishSound(factoryPlaying());
    bench.keeper.tick(at(kStart));
    bench.records.store.state().values.clear();
    bench.recover();
    bench.settle();
    EXPECT_EQ(bench.records.store.state().writes, 1);
}
