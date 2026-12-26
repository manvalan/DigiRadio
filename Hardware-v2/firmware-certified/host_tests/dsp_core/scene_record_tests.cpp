// uses-cert: stamp-file GOLD F4C6-4E48-1FEB-5697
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

/// The record of the test scene.
// uses-cert: stamp GOLD D54D-289E-A9E1-FC0C
Bytes stored()
{
    return SceneRecord::encode(testScene());
}

/// Whether the record with that byte there is refused as damaged.
// uses-cert: stamp GOLD 609C-B1BB-A990-F760
bool refusedWith(std::size_t at, std::uint8_t value)
{
    return isCorrupt<SceneRecord>(resealed(stored(), at, value));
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

// uses-cert: stamp GOLD D536-C44E-B55A-FF16
TEST(SceneRecord, DamageIsCorrupt)
{
    EXPECT_TRUE(refusesEveryDamage<SceneRecord>(stored()));
}

// uses-cert: stamp GOLD 5A8A-27F7-5C0E-0A19
TEST(SceneRecord, ALevelOutOfRangeIsCorrupt)
{
    for (const auto at : {kRadioLevelAt, kEsp32LevelAt}) {
        EXPECT_TRUE(
            refusedWith(at + 1, kFarHighByte));
    }
}

// uses-cert: stamp GOLD AF08-BC34-38CF-A047
TEST(SceneRecord, AnUnknownRoutingOrPowerIsCorrupt)
{
    for (const auto at : {kSpeakerRoutingAt, kToslinkRoutingAt}) {
        EXPECT_TRUE(refusedWith(at, kUnknownRouting));
    }
    for (const auto at : {kSpeakerPowerAt, kToslinkPowerAt}) {
        EXPECT_TRUE(refusedWith(at, kUnknownPower));
    }
}

// uses-cert: stamp GOLD 276C-A15B-5362-F5A1
TEST(SceneRecord, AnOutputThatMayNotBeOffIsCorrupt)
{
    const auto off = static_cast<std::uint8_t>(OutputPower::Off);

    EXPECT_TRUE(refusedWith(kSpeakerPowerAt, off));
    EXPECT_TRUE(refusedWith(kEsp32PowerAt, off));
}

// uses-cert: stamp GOLD D959-2096-B9B9-14C3
TEST(SceneRecord, ANewerRecordSaysSo)
{
    const Bytes newer = resealed(stored(), dsp::kRecordVersionOffset,
                                 kNewerVersion);

    EXPECT_EQ(SceneRecord::decode(newer).error(),
              RecordError::NewerVersion);
}
