// uses-cert: stamp-file GOLD DD8B-470E-CDEB-3B33
/// @file
/// The contract of /api/audio/mixer/scenes.

#include <gtest/gtest.h>

#include <string>

#include "api/scene_shelf_codec.hpp"
#include "fake_scene_mixer.hpp"
#include "scene_shelf_codec_test_constants.hpp"

namespace {

namespace mixer = dsp::mixer;

// uses-cert: stamp GOLD 1F37-04C3-22AE-72DE
TEST(SceneShelfCodec, ShowsTheFactoryShelf)
{
    const api_test::FakeSceneMixer fake;
    EXPECT_EQ(api::serializeSceneShelf(fake.scenes()),
              api_test::kFactoryShelfBody);
}

// uses-cert: stamp GOLD 5CC1-D806-97E3-6716
TEST(SceneShelfCodec, ShowsTheUsedSlotsAndAUserScene)
{
    api::SceneShelfView shelf{
        mixer::UserSceneSlot::fixed(api_test::kLastSlot), {}};
    shelf.user.front() = api::SlotUse::Used;
    shelf.user.back() = api::SlotUse::Used;
    EXPECT_EQ(api::serializeSceneShelf(shelf), api_test::kUsedShelfBody);
}

// uses-cert: stamp GOLD 9F72-1DD8-128D-1906
TEST(SceneShelfCodec, SaysWhenTheStripsWereMoved)
{
    const auto body = api::serializeSceneShelf({std::nullopt, {}});
    EXPECT_NE(body.find(api_test::kCustomActive), std::string::npos);
}

// uses-cert: stamp GOLD B481-3474-45B3-F31C
TEST(SceneShelfCodec, ReadsEveryFactorySceneToApply)
{
    std::size_t at = 0;
    for (const auto body : api_test::kFactoryRecalls) {
        const auto read = api::parseSceneRecall(body);
        ASSERT_TRUE(read) << body;
        EXPECT_EQ(*read, mixer::SceneId{
            static_cast<mixer::FactoryScene>(at++)});
    }
}

// uses-cert: stamp GOLD 08DD-9F4D-34EA-0338
TEST(SceneShelfCodec, ReadsAUserSceneAndTheSlotToSaveOrDelete)
{
    const auto recall = api::parseSceneRecall(api_test::kUserRecall);
    ASSERT_TRUE(recall);
    EXPECT_EQ(*recall, mixer::SceneId{
        mixer::UserSceneSlot::fixed(api_test::kLastSlot)});
    const auto slot = api::parseSceneSlot(api_test::kSlotBody);
    ASSERT_TRUE(slot);
    EXPECT_EQ(slot->value(), api_test::kFirstSlot);
}

// uses-cert: stamp GOLD 8570-B11E-EA6E-4466
TEST(SceneShelfCodec, RefusesASceneThatIsNotThere)
{
    for (const auto& [body, refusal] : api_test::kRefusedRecalls) {
        const auto read = api::parseSceneRecall(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
}

// uses-cert: stamp GOLD D1D0-8149-D38A-4ABF
TEST(SceneShelfCodec, RefusesASlotThatCannotBeWritten)
{
    for (const auto& [body, refusal] : api_test::kRefusedSlots) {
        const auto read = api::parseSceneSlot(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
}

// uses-cert: stamp GOLD 70DF-260E-6D2A-27F2
TEST(SceneShelfCodec, RefusesAMalformedBody)
{
    for (const auto& [body, error] : api_test::kMalformedRecalls) {
        const auto read = api::parseSceneRecall(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{error}) << body;
    }
    for (const auto& [body, error] : api_test::kMalformedSlots) {
        const auto read = api::parseSceneSlot(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{error}) << body;
    }
}

// uses-cert: stamp GOLD CE7E-E2B7-5249-65EA
TEST(SceneShelfCodec, TheCommandsReachThePortAsTheyAre)
{
    api_test::FakeSceneMixer fake;
    EXPECT_TRUE(fake.recall(*api::parseSceneRecall(api_test::kUserRecall)));
    EXPECT_TRUE(fake.save(*api::parseSceneSlot(api_test::kSlotBody)));
    EXPECT_TRUE(fake.clear(*api::parseSceneSlot(api_test::kSlotBody)));
    EXPECT_EQ(fake.saved, fake.cleared);
    EXPECT_EQ(fake.record.commands, api_test::kShelfCommands);
}

}  // namespace
