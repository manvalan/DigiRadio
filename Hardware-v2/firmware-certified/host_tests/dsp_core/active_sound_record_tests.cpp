// uses-cert: stamp-file GOLD 57DA-2F1E-CE26-37D9
/// @file
/// Host tests of the stored form of the active sound state.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/active_sound_record.hpp"
#include "record_test_support.hpp"

namespace {

using namespace record_test;
using dsp::ActiveSoundRecord;
using dsp::ActiveSoundState;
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

// uses-cert: stamp GOLD 22CE-E033-2C7E-6FEA
TEST(ActiveSoundRecord, ANewerRecordSaysSo)
{
    const Bytes newer = resealed(stored(), dsp::kRecordVersionOffset,
                                 kNewerVersion);

    EXPECT_EQ(ActiveSoundRecord::decode(newer).error(),
              RecordError::NewerVersion);
}
