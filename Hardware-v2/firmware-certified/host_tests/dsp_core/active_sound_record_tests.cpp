// uses-cert: stamp-file GOLD 861C-E378-9876-9438
/// @file
/// Host tests of the stored form of the active sound state.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/active_sound_record.hpp"
#include "dsp/preset_record.hpp"
#include "dsp/preset_record_constants.hpp"
#include "dsp/scene_record.hpp"
#include "dsp/scene_record_constants.hpp"
#include "record_test_preset.hpp"
#include "record_test_scene.hpp"
#include "record_test_support.hpp"

namespace {

using namespace record_test;
using dsp::ActiveSoundRecord;
using dsp::ActiveSoundState;
using dsp::CustomScene;
using dsp::FactoryPreset;
using dsp::RecordError;
using dsp::mixer::FactoryScene;
using dsp::mixer::OutputPower;

/// A user scene, the last factory preset, the optical output on.
// uses-cert: stamp GOLD CF98-9F38-67C0-D6A3
ActiveSoundState userSceneState()
{
    return {*dsp::mixer::UserSceneSlot::make(kLastSceneSlot),
            FactoryPreset::Jazz, OutputPower::On};
}

/// Its record.
// uses-cert: stamp GOLD C4F0-5644-38DC-0D9A
Bytes stored()
{
    return ActiveSoundRecord::encode(userSceneState());
}

/// Whether the record with those two bytes there is refused.
// uses-cert: stamp GOLD D365-21CC-79AE-E351
bool refusedWith(std::size_t at, std::uint8_t value)
{
    return isCorrupt<ActiveSoundRecord>(resealed(stored(), at, value));
}

/// The state that comes back from the record of the state.
// uses-cert: stamp GOLD 9994-BCCC-8AC4-AA63
ActiveSoundState roundTrip(const ActiveSoundState& state)
{
    return ActiveSoundRecord::decode(ActiveSoundRecord::encode(state))
        .value();
}

/// The strips of the test scene, moved by hand.
// uses-cert: stamp GOLD 3B0C-B574-E388-4E0C
CustomScene movedScene()
{
    return CustomScene::of(testScene(dsp::MuteState::Muted, kSpeakerGain));
}

/// A state whose scene and curve are both the listener's own.
// uses-cert: stamp GOLD 6B4F-E9B2-0B58-C031
ActiveSoundState customState()
{
    return {movedScene(), testPreset().curve, OutputPower::On};
}

/// The payload of another record: what lies between its header and CRC.
// uses-cert: stamp GOLD 2631-39B2-7D9E-009F
Bytes payloadIn(const Bytes& record)
{
    return {record.begin() + dsp::kSoundRecordHeaderBytes,
            record.end() - dsp::kRecordCrcBytes};
}

/// The bands as a preset record holds them.
// uses-cert: stamp GOLD 89E7-BAB9-78F9-E0C9
Bytes storedBands()
{
    const Bytes preset = payloadIn(dsp::PresetRecord::encode(testPreset()));
    return {preset.begin() + dsp::kPresetBandsOffset, preset.end()};
}

/// Whether the record of the custom state with that byte changed is
/// refused.
// uses-cert: stamp GOLD 8F98-56F4-B7DC-1237
bool customRefusedWith(const ActiveSoundState& state, std::size_t at,
                       std::uint8_t value)
{
    return isCorrupt<ActiveSoundRecord>(
        resealed(ActiveSoundRecord::encode(state), at, value));
}

}  // namespace

// uses-cert: stamp GOLD D5BC-8989-F27F-F96D
TEST(ActiveSoundRecord, TheFactoryStateIsRadioNeutralOpticalOff)
{
    const ActiveSoundState expected{FactoryScene::Radio,
                                    FactoryPreset::Neutral,
                                    OutputPower::Off};

    EXPECT_EQ(dsp::kFactoryActiveSound, expected);
}

// uses-cert: stamp GOLD EC89-E58D-9A35-882B
TEST(ActiveSoundRecord, TheBytesFollowTheDocumentedLayout)
{
    const Bytes bytes = stored();

    ASSERT_EQ(bytes.size(), kActiveBody.size() + dsp::kRecordCrcBytes);
    EXPECT_TRUE(std::ranges::equal(
        kActiveBody, std::span(bytes).first(kActiveBody.size())));
}

// uses-cert: stamp GOLD B12B-8CFF-84A2-7C2D
TEST(ActiveSoundRecord, BothKindsOfNameComeBack)
{
    const ActiveSoundState userPreset{
        FactoryScene::RadioPlusPhone,
        *dsp::UserPresetSlot::make(kLastPresetSlot), OutputPower::Off};

    EXPECT_EQ(roundTrip(userSceneState()), userSceneState());
    EXPECT_EQ(roundTrip(userPreset), userPreset);
}

// uses-cert: stamp GOLD FECF-8B47-F5D5-C61D
TEST(ActiveSoundRecord, EveryFactoryNameComesBack)
{
    const auto presets = static_cast<int>(FactoryPreset::Jazz);
    const auto scenes = static_cast<int>(FactoryScene::RadioPlusPhone);

    for (int number = 0; number <= presets; ++number) {
        const ActiveSoundState state{
            static_cast<FactoryScene>(std::min(number, scenes)),
            static_cast<FactoryPreset>(number), OutputPower::Off};
        EXPECT_EQ(roundTrip(state), state) << number;
    }
}

// uses-cert: stamp GOLD 60EE-4463-7ACB-63C0
TEST(ActiveSoundRecord, DamageIsCorrupt)
{
    EXPECT_TRUE(refusesEveryDamage<ActiveSoundRecord>(stored()));
}

// uses-cert: stamp GOLD B850-B424-48E4-E5FF
TEST(ActiveSoundRecord, AnUnknownSceneIsCorrupt)
{
    EXPECT_TRUE(refusedWith(kSceneKindAt, kUnknownName));
    EXPECT_TRUE(refusedWith(kSceneValueAt, kSceneSlotBelow));
    EXPECT_TRUE(refusedWith(kSceneValueAt, kSceneSlotAbove));
    const Bytes factory = resealed(stored(), kSceneKindAt, kFactoryName);
    EXPECT_TRUE(isCorrupt<ActiveSoundRecord>(
        resealed(factory, kSceneValueAt, kUnknownFactoryScene)));
}

// uses-cert: stamp GOLD 46C2-4523-F435-527C
TEST(ActiveSoundRecord, AnUnknownPresetIsCorrupt)
{
    EXPECT_TRUE(refusedWith(kPresetKindAt, kUnknownName));
    EXPECT_TRUE(refusedWith(kPresetValueAt, kUnknownFactoryPreset));
    const Bytes user = resealed(stored(), kPresetKindAt, kUserName);
    EXPECT_TRUE(isCorrupt<ActiveSoundRecord>(
        resealed(user, kPresetValueAt, kPresetSlotAbove)));
}

// uses-cert: stamp GOLD 3C5C-B4DB-5D22-7150
TEST(ActiveSoundRecord, AnUnknownPowerIsCorrupt)
{
    EXPECT_TRUE(refusedWith(kOpticalAt, kUnknownName));
}

// uses-cert: stamp GOLD 100B-767A-6F4A-4241
TEST(ActiveSoundRecord, ANewerRecordSaysSo)
{
    const Bytes newer = resealed(stored(), dsp::kRecordVersionOffset,
                                 kNewerActiveVersion);

    EXPECT_EQ(ActiveSoundRecord::decode(newer).error(),
              RecordError::NewerVersion);
}

/// A record written before the custom form loads with its names.
// uses-cert: stamp GOLD DB35-4AAD-8EFC-EC37
TEST(ActiveSoundRecord, AnOlderRecordKeepsItsNames)
{
    const Bytes old = resealed(stored(), dsp::kRecordVersionOffset,
                               kOldActiveVersion);

    EXPECT_EQ(ActiveSoundRecord::decode(old).value(), userSceneState());
}

/// Version zero was never written.
// uses-cert: stamp GOLD 2318-4DAB-C0C9-CE65
TEST(ActiveSoundRecord, VersionZeroIsCorrupt)
{
    EXPECT_TRUE(refusedWith(dsp::kRecordVersionOffset, kVersionZero));
}

/// A custom scene keeps no mute, no speaker level and no optical power:
/// each has its own owner.
// uses-cert: stamp GOLD 6F51-4CD6-EF35-DD1E
TEST(CustomScene, KeepsOnlyWhatIsItsOwn)
{
    using dsp::mixer::StereoRouting;
    const auto kept = testScene().withOutput(
        dsp::MixerOutput::Toslink,
        {kToslinkGain, dsp::MuteState::Passing, StereoRouting::RightOnly,
         OutputPower::Off});

    EXPECT_EQ(movedScene().scene(), kept.value());
    EXPECT_EQ(movedScene(), CustomScene::of(testScene()));
}

/// A custom scene and a custom curve come back whole.
// uses-cert: stamp GOLD 24F7-2EC3-704F-4BAE
TEST(ActiveSoundRecord, TheCustomFormsComeBack)
{
    const ActiveSoundState scene{movedScene(), FactoryPreset::Jazz,
                                 OutputPower::Off};
    const ActiveSoundState curve{FactoryScene::Radio, testPreset().curve,
                                 OutputPower::Off};

    EXPECT_EQ(roundTrip(scene), scene);
    EXPECT_EQ(roundTrip(curve), curve);
    EXPECT_EQ(roundTrip(customState()), customState());
}

/// After the five bytes of the names come the payload of the scene record
/// and the bands of the preset record.
// uses-cert: stamp GOLD 6509-8BAD-0B66-DA0F
TEST(ActiveSoundRecord, TheCustomFormsFollowTheDocumentedLayout)
{
    const Bytes bytes = ActiveSoundRecord::encode(customState());
    const Bytes scene =
        payloadIn(dsp::SceneRecord::encode(movedScene().scene()));
    const Bytes head{'A',         dsp::kActiveRecordVersion,
                     kCustomName, 0,
                     kCustomName, 0,
                     1};
    Bytes want = head;
    want.insert(want.end(), scene.begin(), scene.end());
    const Bytes bands = storedBands();
    want.insert(want.end(), bands.begin(), bands.end());

    ASSERT_EQ(bytes.size(), want.size() + dsp::kRecordCrcBytes);
    EXPECT_TRUE(std::ranges::equal(want,
                                   std::span(bytes).first(want.size())));
}

/// Every damage to a record with the custom forms is found.
// uses-cert: stamp GOLD 9233-AF81-3178-DF37
TEST(ActiveSoundRecord, DamageToACustomFormIsCorrupt)
{
    EXPECT_TRUE(refusesEveryDamage<ActiveSoundRecord>(
        ActiveSoundRecord::encode(customState())));
}

/// A custom name has no value, and what follows it must be in range.
// uses-cert: stamp GOLD 3C80-9E7A-EDCA-C3D6
TEST(ActiveSoundRecord, ARefusedCustomValueIsCorrupt)
{
    const ActiveSoundState scene{movedScene(), FactoryPreset::Jazz,
                                 OutputPower::Off};
    const ActiveSoundState curve{FactoryScene::Radio, testPreset().curve,
                                 OutputPower::Off};

    EXPECT_TRUE(customRefusedWith(scene, kSceneValueAt, 1));
    EXPECT_TRUE(customRefusedWith(curve, kPresetValueAt, 1));
    EXPECT_TRUE(customRefusedWith(scene, kCustomAt + 1, kFarHighByte));
    EXPECT_TRUE(
        customRefusedWith(curve, kCustomAt + kBandTypeAt, kUnknownBandType));
}

/// A name that says custom with nothing after it, and a custom form in a
/// record of the older version, are refused.
// uses-cert: stamp GOLD 8594-A29A-C863-A428
TEST(ActiveSoundRecord, AMissingOrUnexpectedCustomFormIsCorrupt)
{
    EXPECT_TRUE(refusedWith(kSceneKindAt, kCustomName));
    EXPECT_TRUE(refusedWith(kPresetKindAt, kCustomName));
    EXPECT_TRUE(customRefusedWith(
        customState(), dsp::kRecordVersionOffset, kOldActiveVersion));
}
