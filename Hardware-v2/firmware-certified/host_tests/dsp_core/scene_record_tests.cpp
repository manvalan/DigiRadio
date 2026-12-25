// uses-cert: stamp-file GOLD F1ED-D12A-FCAB-0771
/// @file
/// Host tests of the stored form of a scene.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/factory_scenes.hpp"
#include "dsp/scene_record.hpp"
#include "record_test_scene.hpp"
#include "record_test_support.hpp"

namespace {

using namespace record_test;
using dsp::RecordError;
using dsp::SceneRecord;
using dsp::mixer::FactoryScene;
using dsp::MixerOutput;
using dsp::mixer::OutputPower;

/// Whether the bytes are refused as damaged.
// uses-cert: stamp GOLD 7039-AE26-9F91-272B
bool isCorrupt(const Bytes& bytes)
{
    const auto decoded = SceneRecord::decode(bytes);
    return !decoded && decoded.error() == RecordError::Corrupt;
}

/// The record of the test scene.
// uses-cert: stamp GOLD D54D-289E-A9E1-FC0C
Bytes stored()
{
    return SceneRecord::encode(testScene());
}

}  // namespace

// uses-cert: stamp GOLD 083F-AC9D-3978-4822
TEST(SceneRecord, TheBytesFollowTheDocumentedLayout)
{
    const Bytes bytes = stored();

    ASSERT_EQ(bytes.size(), kSceneBody.size() + dsp::kRecordCrcBytes);
    EXPECT_TRUE(std::ranges::equal(
        kSceneBody, std::span(bytes).first(kSceneBody.size())));
}

// uses-cert: stamp GOLD 0229-375A-3924-4F72
TEST(SceneRecord, ASceneComesBack)
{
    const auto decoded = SceneRecord::decode(stored());

    ASSERT_TRUE(decoded.has_value() && decoded->has_value());
    EXPECT_EQ(**decoded, testScene());
}

// uses-cert: stamp GOLD 3A38-6941-BB75-6A3A
TEST(SceneRecord, EveryFactorySceneComesBack)
{
    for (const auto which :
         {FactoryScene::Radio, FactoryScene::Bluetooth,
          FactoryScene::WebRadio, FactoryScene::RadioPlusPhone}) {
        const auto scene = dsp::mixer::factoryScene(which);
        EXPECT_EQ(**SceneRecord::decode(SceneRecord::encode(scene)), scene);
    }
}

// uses-cert: stamp GOLD FB47-065A-E7E5-F44B
TEST(SceneRecord, MutesAreNotStored)
{
    const auto muted = testScene(dsp::MuteState::Muted);

    EXPECT_EQ(SceneRecord::encode(muted), stored());
}

// uses-cert: stamp GOLD 1D08-CABF-6DFC-8BE3
TEST(SceneRecord, TheSpeakerLevelIsNotStored)
{
    const auto quiet = testScene(dsp::MuteState::Passing, kSpeakerGain);

    const auto decoded = SceneRecord::decode(SceneRecord::encode(quiet));

    EXPECT_EQ((**decoded).output(MixerOutput::BtSpeaker).level,
              dsp::mixer::kUnityChannel);
}

// uses-cert: stamp GOLD 4922-DEAC-671E-D4B7
TEST(SceneRecord, AnEmptyRecordHoldsNoScene)
{
    const auto decoded = SceneRecord::decode(SceneRecord::empty());

    ASSERT_TRUE(decoded.has_value());
    EXPECT_FALSE(decoded->has_value());
}

// uses-cert: stamp GOLD 93BA-DA95-5E87-F1C8
TEST(SceneRecord, DamageIsCorrupt)
{
    for (std::size_t at = 0; at < stored().size(); ++at) {
        EXPECT_TRUE(isCorrupt(flipped(stored(), at))) << at;
    }
    EXPECT_TRUE(isCorrupt(truncated(stored())));
    EXPECT_TRUE(isCorrupt(lengthened(stored())));
}

// uses-cert: stamp GOLD 4FFE-376A-23E3-79E9
TEST(SceneRecord, ALevelOutOfRangeIsCorrupt)
{
    for (const auto at : {kRadioLevelAt, kEsp32LevelAt}) {
        EXPECT_TRUE(
            isCorrupt(resealed(stored(), at + 1, kFarHighByte)));
    }
}

// uses-cert: stamp GOLD 9E96-0FDD-0884-F3C2
TEST(SceneRecord, AnUnknownRoutingOrPowerIsCorrupt)
{
    for (const auto at : {kSpeakerRoutingAt, kToslinkRoutingAt}) {
        EXPECT_TRUE(isCorrupt(resealed(stored(), at, kUnknownRouting)));
    }
    for (const auto at : {kSpeakerPowerAt, kToslinkPowerAt}) {
        EXPECT_TRUE(isCorrupt(resealed(stored(), at, kUnknownPower)));
    }
}

// uses-cert: stamp GOLD 71C7-F3AF-9A80-C8FD
TEST(SceneRecord, AnOutputThatMayNotBeOffIsCorrupt)
{
    const auto off = static_cast<std::uint8_t>(OutputPower::Off);

    EXPECT_TRUE(isCorrupt(resealed(stored(), kSpeakerPowerAt, off)));
    EXPECT_TRUE(isCorrupt(resealed(stored(), kEsp32PowerAt, off)));
}

// uses-cert: stamp GOLD D959-2096-B9B9-14C3
TEST(SceneRecord, ANewerRecordSaysSo)
{
    const Bytes newer = resealed(stored(), dsp::kRecordVersionOffset,
                                 kNewerVersion);

    EXPECT_EQ(SceneRecord::decode(newer).error(),
              RecordError::NewerVersion);
}
