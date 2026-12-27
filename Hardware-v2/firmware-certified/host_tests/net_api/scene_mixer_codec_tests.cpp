// uses-cert: stamp-file GOLD D29F-3D2D-AEED-4514
/// @file
/// The contract of /api/audio/mixer on program v6.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <variant>
#include <vector>

#include "api/mixer_codec.hpp"
#include "api/scene_mixer_codec.hpp"
#include "api_sound_test_samples.hpp"
#include "fake_mixer.hpp"
#include "fake_scene_mixer.hpp"
#include "scene_mixer_codec_test_constants.hpp"

namespace {

namespace mixer = dsp::mixer;
namespace scene = dsp::mixer::scene;

/// Radio and phone, the outputs moved.
// uses-cert: stamp GOLD 5190-6A73-A2F2-BD43
api::SceneMixerView busyView()
{
    auto playing =
        mixer::factoryScene(mixer::FactoryScene::RadioPlusPhone);
    playing = *playing.withOutput(dsp::MixerOutput::BtSpeaker,
        {*mixer::ChannelGain::make(api_test::kSpeakerLowered),
         dsp::MuteState::Muted, mixer::StereoRouting::Stereo,
         mixer::OutputPower::On});
    playing = *playing.withOutput(dsp::MixerOutput::Toslink,
        {*mixer::ChannelGain::make(api_test::kOpticalLowered),
         dsp::MuteState::Passing, mixer::StereoRouting::Mono,
         mixer::OutputPower::On});
    return {playing, std::nullopt,
            *mixer::Headroom::make(api_test::kSummedRoom),
            dsp::MixerInput::Bluetooth,
            {mixer::InputAvailability::Available,
             mixer::InputAvailability::Available,
             mixer::InputAvailability::Unavailable}};
}

/// The meters of the three inputs.
// uses-cert: stamp GOLD 53AC-C360-7B39-FC50
api::DspVuView inputMeters()
{
    using api_test::kBusyMeters;
    api::DspVuView meters;
    meters.radio = kBusyMeters[0];
    meters.bluetooth = kBusyMeters[1];
    meters.esp32 = kBusyMeters[2];
    return meters;
}

/// The names of the members between one brace and the next.
// uses-cert: stamp GOLD 151B-BC30-0EB3-64F5
std::vector<std::vector<std::string>> namesByObject(const std::string& body)
{
    std::vector<std::vector<std::string>> objects(1);
    for (auto end = body.find("\":"); end != std::string::npos;
         end = body.find("\":", end + 1)) {
        const auto start = body.rfind('"', end - 1);
        const auto open = static_cast<std::size_t>(std::count(
            body.begin(), body.begin() + static_cast<long>(start), '{'));
        objects.resize(std::max(objects.size(), open + 1));
        objects[open].push_back(body.substr(start + 1, end - start - 1));
    }
    return objects;
}

// uses-cert: stamp GOLD B869-6C93-F75C-4B76
TEST(SceneMixerCodec, ShowsTheFactoryState)
{
    const api_test::FakeSceneMixer fake;
    EXPECT_EQ(api::serializeSceneMixer(fake.view(), std::nullopt),
              api_test::kFactoryMixerBody);
}

// uses-cert: stamp GOLD 1EFD-9CF5-0F80-C799
TEST(SceneMixerCodec, ShowsAChangedStateWithItsMeters)
{
    EXPECT_EQ(api::serializeSceneMixer(busyView(), inputMeters()),
              api_test::kBusyMixerBody);
}

// uses-cert: stamp GOLD 2E0C-36C5-7873-C40F
TEST(SceneMixerCodec, EveryMemberOfTheV51BodyIsStillThere)
{
    const api_test::FakeMixer old;
    const auto before = namesByObject(
        api::serializeMixer(old.view(), api_test::sampleVu()));
    const auto after = namesByObject(api::serializeSceneMixer(
        busyView(), api_test::sampleVu()));
    ASSERT_LE(before.size(), after.size());
    for (std::size_t at = 0; at < before.size(); ++at) {
        for (const auto& name : before[at]) {
            EXPECT_NE(std::ranges::find(after[at], name), after[at].end())
                << name;
        }
    }
}

// uses-cert: stamp GOLD 968D-1F47-09DC-B6FC
TEST(SceneMixerCodec, ReadsEveryMemberAsItsChange)
{
    const auto read = api::parseSceneChanges(api_test::kEveryChangeBody);
    ASSERT_TRUE(read);
    ASSERT_EQ(read->size(), api_test::kEveryChangeCount);
    auto change = read->begin();
    const auto level = std::get<scene::SetInputLevel>(*change++);
    EXPECT_EQ(level.input, dsp::MixerInput::Bluetooth);
    EXPECT_EQ(level.level.value(), api_test::kAskedInputDeciDb);
    EXPECT_EQ(std::get<scene::SetInputMute>(*change++).mute,
              dsp::MuteState::Muted);
    const auto out = std::get<scene::SetOutputLevel>(*change++);
    EXPECT_EQ(out.output, dsp::MixerOutput::Toslink);
    EXPECT_EQ(out.level.value(), api_test::kAskedOutputDeciDb);
    EXPECT_EQ(std::get<scene::SetOutputMute>(*change++).mute,
              dsp::MuteState::Passing);
    EXPECT_EQ(std::get<scene::SetOutputRouting>(*change++).routing,
              mixer::StereoRouting::Swapped);
    EXPECT_EQ(std::get<scene::SetOutputPower>(*change).power,
              mixer::OutputPower::On);
}

// uses-cert: stamp GOLD 38D7-CF67-E7BD-72BB
TEST(SceneMixerCodec, TwoEqualChannelsAreOneLevel)
{
    for (const auto body : api_test::kPairedBodies) {
        const auto read = api::parseSceneChanges(body);
        ASSERT_TRUE(read) << body;
        ASSERT_EQ(read->size(), 1);
        EXPECT_EQ(std::get<scene::SetInputLevel>(read->front())
                      .level.value(),
                  api_test::kAskedInputDeciDb);
    }
}

// uses-cert: stamp GOLD 0B51-4B5D-11C9-EB77
TEST(SceneMixerCodec, RefusesWithItsName)
{
    for (const auto& [body, refusal] : api_test::kRefusedMixerBodies) {
        const auto read = api::parseSceneChanges(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{refusal}) << body;
    }
}

// uses-cert: stamp GOLD DF3E-2D93-6448-5D84
TEST(SceneMixerCodec, RefusesAMalformedBody)
{
    for (const auto& [body, error] : api_test::kMalformedMixerBodies) {
        const auto read = api::parseSceneChanges(body);
        ASSERT_FALSE(read) << body;
        EXPECT_EQ(read.error(), api::BodyFailure{error}) << body;
    }
}

// uses-cert: stamp GOLD 161C-26AA-6E1F-B276
TEST(SceneMixerCodec, TheChangesReachThePortAsTheyAre)
{
    api_test::FakeSceneMixer fake;
    const auto read = api::parseSceneChanges(api_test::kEveryChangeBody);
    ASSERT_TRUE(read);
    EXPECT_TRUE(fake.apply(*read));
    EXPECT_EQ(fake.changes.size(), api_test::kEveryChangeCount);
}

}  // namespace
