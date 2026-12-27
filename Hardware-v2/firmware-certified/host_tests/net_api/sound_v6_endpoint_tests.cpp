// uses-cert: stamp-file GOLD 8922-A1FE-7CE0-43AA
/// @file
/// The routes of scenes, equalizer and outputs of the v6 sound.

#include <gtest/gtest.h>

#include <string>

#include "api/output_codec.hpp"
#include "api/sound_v6_endpoints.hpp"
#include "dsp/imported_biquad.hpp"
#include "endpoint_test_support.hpp"
#include "fake_equalizer.hpp"
#include "fake_level_meters.hpp"
#include "fake_outputs.hpp"
#include "fake_scene_mixer.hpp"
#include "sound_v6_endpoint_test_constants.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// The ports behind the endpoints.
// uses-cert: stamp GOLD 65A3-F8B7-7B91-9B5D
struct Fakes {
    api_test::FakeSceneMixer mixer;
    api_test::FakeEqualizer equalizer;
    api_test::FakeOutputs outputs;
    api_test::FakeLevelMeters meters;
};

// uses-cert: stamp GOLD A24C-771F-C6FC-8E15
struct Rig {
    Fakes fakes;
    api_test::FakeCommandGate gate;
    api::SceneMixerEndpoint mixing{{fakes.mixer, fakes.meters}, gate};
    api::SceneShelfEndpoint shelf{fakes.mixer, gate};
    api::EqualizerEndpoint eq{fakes.equalizer, gate};
    api::OutputEndpoint optical{
        fakes.outputs, dsp::MixerOutput::Toslink, gate};
};

constexpr char kOk[] = R"({"status":"ok"})";
constexpr char kSlotOne[] = R"({"slot":1})";

}  // namespace

// uses-cert: stamp GOLD 1254-01E4-D806-2F31
TEST(SoundV6Api, AQueryAsksToReadAndAWriteToWrite)
{
    Rig rig;
    EXPECT_EQ(rig.mixing.handle(requestOf(HttpMethod::Get)).status,
              HttpStatus::Ok);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioRead);
    static_cast<void>(rig.shelf.handle(
        requestOf(HttpMethod::Delete, kSlotOne)));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioWrite);
}

// uses-cert: stamp GOLD 483C-A1CC-A158-329D
TEST(SoundV6Api, EachMethodOfTheScenesReachesItsCall)
{
    Rig rig;
    const std::string factory = R"({"kind":"factory","id":"radio"})";
    EXPECT_EQ(rig.shelf.handle(requestOf(HttpMethod::Post, factory)).body,
              kOk);
    EXPECT_EQ(rig.shelf.handle(requestOf(HttpMethod::Put, kSlotOne)).body,
              kOk);
    EXPECT_EQ(rig.shelf.handle(requestOf(HttpMethod::Delete, kSlotOne)).body,
              kOk);
    EXPECT_TRUE(rig.fakes.mixer.recalled && rig.fakes.mixer.saved
                && rig.fakes.mixer.cleared);
}

// uses-cert: stamp GOLD D66D-77B6-3D0A-8E64
TEST(SoundV6Api, EachMethodOfTheEqualizerReachesItsCall)
{
    Rig rig;
    const std::string preset =
        R"({"preset":{"kind":"factory","id":"voice"}})";
    static_cast<void>(rig.eq.handle(requestOf(HttpMethod::Put, preset)));
    static_cast<void>(rig.eq.handle(
        requestOf(HttpMethod::Post, R"({"slot":0,"name":"A"})")));
    static_cast<void>(rig.eq.handle(
        requestOf(HttpMethod::Delete, R"({"slot":0})")));
    EXPECT_TRUE(rig.fakes.equalizer.recalled
                && rig.fakes.equalizer.saved
                && rig.fakes.equalizer.cleared);
}

// uses-cert: stamp GOLD C4B0-A601-7F8B-BDCD
TEST(SoundV6Api, ARefusalIsAConflictByItsName)
{
    Rig rig;
    rig.fakes.mixer.record.refusal = api::SoundRefusal::UnknownScene;
    const auto response =
        rig.shelf.handle(requestOf(HttpMethod::Delete, kSlotOne));
    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"error":"unknown_scene"})");
}

/// The input that may not be used is named in the body.
// uses-cert: stamp GOLD 52DA-50AE-0FB3-FA26
TEST(SoundV6Api, AnUnavailableInputIsNamedByBothMixerRoutes)
{
    Rig rig;
    rig.fakes.mixer.record.refusal =
        api::SoundRefusal::BluetoothUnavailable;
    const auto edited = rig.mixing.handle(requestOf(HttpMethod::Put,
        R"({"inputs":[{"id":"bluetooth","level_db":0}]})"));
    const auto recalled = rig.shelf.handle(requestOf(HttpMethod::Post,
        R"({"kind":"factory","id":"bluetooth"})"));
    for (const auto& response : {edited, recalled}) {
        EXPECT_EQ(response.status, HttpStatus::Conflict);
        EXPECT_EQ(response.body,
            R"({"error":"input_unavailable","input":"bluetooth"})");
    }
}

// uses-cert: stamp GOLD D2ED-2101-85F8-FB52
TEST(SoundV6Api, AHeldSoundIsAnsweredAsOnEveryRoute)
{
    Rig rig;
    rig.fakes.outputs.record.refusal = api::SoundRefusal::HeldOta;
    const auto response = rig.optical.handle(
        requestOf(HttpMethod::Put, R"({"power":"on"})"));
    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"error":"sound_held","reason":"ota"})");
}

// uses-cert: stamp GOLD C201-7447-073A-912B
TEST(SoundV6Api, ABrokenBodyAsksNothing)
{
    Rig rig;
    EXPECT_EQ(rig.eq.handle(requestOf(HttpMethod::Put, "{")).status,
              HttpStatus::BadRequest);
    EXPECT_EQ(rig.fakes.equalizer.record.commands, 0);
}

/// A coefficient read and written back is the same word of the program.
// uses-cert: stamp GOLD 7BDA-A282-187C-9C84
TEST(SoundV6Api, ACorrectionSurvivesTheRoundTripOfItsNumbers)
{
    api::ImportedStages stages;
    stages.fill(api_test::kFineStage);
    const api::OutputView view{dsp::MixerOutput::Toslink,
        dsp::mixer::OutputPower::Off, stages, {}};
    const std::string shown = api::serializeOutput(view);
    const std::string body = "{\"correction\":["
        + shown.substr(shown.find('[') + 1,
                       shown.rfind(']') - shown.find('[') - 1)
        + "]}";
    const auto parsed =
        api::parseOutputChange(dsp::MixerOutput::Toslink, body);
    ASSERT_TRUE(parsed);
    ASSERT_TRUE(parsed->correction);
    const auto& back = parsed->correction->imported.front();
    EXPECT_EQ(back.b0, api_test::kFineStage.b0);
    EXPECT_EQ(back.a1, api_test::kFineStage.a1);
    EXPECT_EQ(dsp::importCoeffs(back),
              dsp::importCoeffs(api_test::kFineStage));
}
