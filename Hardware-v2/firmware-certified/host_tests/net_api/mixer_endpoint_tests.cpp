// uses-cert: stamp-file GOLD 7114-4103-6F54-B81E
/// @file
/// GET and PUT /api/audio/mixer.

#include <gtest/gtest.h>

#include <limits>
#include <string>
#include <variant>

#include "api/mixer_codec.hpp"
#include "api/mixer_endpoint.hpp"
#include "api_sound_test_samples.hpp"
#include "endpoint_test_support.hpp"
#include "fake_level_meters.hpp"
#include "fake_mixer.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// The sample mixer with the sample meters.
constexpr char kMixer[] =
    R"({"listening":"radio","sum":false,"inputs":[)"
    R"({"id":"radio","level_db":0.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-24,"max_db":12,"meter_db":[-12.3,-6.0]},)"
    R"({"id":"bluetooth","level_db":-3.5,"muted":false,)"
    R"("level":"variable","mute":"ramped","min_db":-24,"max_db":12,)"
    R"("meter_db":[-120.0,-0.5]},)"
    R"({"id":"esp32","level_db":0.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-24,"max_db":12,"meter_db":[0.0,-18.2]}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-30.0,"muted":true,)"
    R"("level":"variable","mute":"ramped"},)"
    R"({"id":"toslink","level_db":0.0,"level":"fixed",)"
    R"("mute":"unavailable"},)"
    R"({"id":"esp32","level_db":0.0,"level":"fixed",)"
    R"("mute":"unavailable"}]})";

/// The endpoint over its fakes.
// uses-cert: stamp GOLD B40E-CF8B-2BE5-6599
struct Rig {
    api_test::FakeMixer mixer;
    api_test::FakeLevelMeters meters;
    api_test::FakeCommandGate gate;
    api::MixerEndpoint endpoint{{mixer, meters}, gate};
};

/// PUT of that body.
// uses-cert: stamp GOLD 951C-DCE7-B791-160E
boot::HttpResponse put(Rig& rig, const std::string& body)
{
    return rig.endpoint.handle(requestOf(HttpMethod::Put, body));
}

/// The answer of a body that is not taken, with nothing asked.
// uses-cert: stamp GOLD BED9-3629-79B0-56EF
void expectBadRequest(const std::string& body, const std::string& reason)
{
    Rig rig;
    const auto response = put(rig, body);
    EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":")" + reason + "\"}") << body;
    EXPECT_EQ(rig.mixer.applied, 0) << body;
}

}  // namespace

// uses-cert: stamp GOLD 7D5C-08E9-F17F-9969
TEST(MixerApi, ShowsEveryStripWithWhatItLetsBeDone)
{
    Rig rig;
    rig.meters.bars = api_test::sampleVu();

    const auto response =
        rig.endpoint.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kMixer);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioRead);
    EXPECT_EQ(rig.mixer.applied, 0);
}

// uses-cert: stamp GOLD A75D-644A-A70D-07AC
TEST(MixerApi, MetersThatCannotBeReadAreNull)
{
    Rig rig;
    rig.meters.failure = api::PortFailure::AnalogOff;

    const auto response =
        rig.endpoint.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_NE(response.body.find(R"("meter_db":null})"), std::string::npos);
}

// uses-cert: stamp GOLD 15D2-04D8-E68E-A46B
TEST(MixerApi, APartialPutAsksOnlyWhatItNames)
{
    Rig rig;

    const auto response = put(rig,
        R"({"inputs":[{"id":"bluetooth","level_db":-3.04}],)"
        R"("outputs":[{"id":"bt_speaker","muted":true,"level_db":-25}]})");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"ok"})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioWrite);
    ASSERT_EQ(rig.mixer.asked.size(), api_test::kAskedChanges);
    const auto& trim =
        std::get<dsp::mixer::SetInputLevel>(rig.mixer.asked.front());
    EXPECT_EQ(trim.input, dsp::MixerInput::Bluetooth);
    EXPECT_EQ(trim.level, api_test::kAskedTrimDeciDb);
    const auto& volume =
        std::get<dsp::mixer::SetOutputLevel>(rig.mixer.asked[1]);
    EXPECT_EQ(volume.level, api_test::kAskedVolumeDeciDb);
    const auto& mute =
        std::get<dsp::mixer::SetOutputMute>(rig.mixer.asked.back());
    EXPECT_EQ(mute.mute, dsp::MuteState::Muted);
}

// uses-cert: stamp GOLD F1C6-9FC5-E7B0-58D4
TEST(MixerApi, ARefusalIs409WithItsName)
{
    Rig rig;
    rig.mixer.refusal = dsp::MixerRefusal::FixedLevel;

    const auto response =
        put(rig, R"({"outputs":[{"id":"toslink","level_db":-3}]})");

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"error":"fixed_level"})");
}

// uses-cert: stamp GOLD D5AC-AE00-C2D7-DB92
TEST(MixerApi, ALevelBeyondEveryStripIsStillALevel)
{
    Rig rig;

    put(rig, R"({"inputs":[{"id":"radio","level_db":1e300}]})");

    ASSERT_EQ(rig.mixer.asked.size(), 1);
    EXPECT_EQ(std::get<dsp::mixer::SetInputLevel>(rig.mixer.asked.front())
                  .level,
              api_test::kBoundDeciDb);
}

// uses-cert: stamp GOLD 5F4B-F016-C6BD-0699
TEST(MixerApi, AnUnreadableBodyOrAnUnknownStripAsksNothing)
{
    expectBadRequest("{", "invalid_json");
    expectBadRequest("{}", "missing_field");
    expectBadRequest(R"({"inputs":[]})", "missing_field");
    expectBadRequest(R"({"inputs":[{"id":"radio"}]})", "missing_field");
    expectBadRequest(R"({"inputs":[{"muted":true}]})", "missing_field");
    expectBadRequest(R"({"inputs":[{"id":"phono","muted":true}]})",
                     "missing_field");
    expectBadRequest(R"({"outputs":[{"id":"radio","muted":true}]})",
                     "missing_field");
    expectBadRequest(R"({"inputs":[{"id":"radio","muted":1}]})",
                     "missing_field");
    expectBadRequest(R"({"inputs":[{"id":"radio","level_db":"3"}]})",
                     "missing_field");
    expectBadRequest(R"({"inputs":{"id":"radio"}})", "missing_field");
}

// uses-cert: stamp GOLD 6CC9-93D4-7D7E-2A83
TEST(MixerApi, TheSameStripTwiceAsksNothing)
{
    expectBadRequest(R"({"inputs":[{"id":"radio","muted":true},)"
                     R"({"id":"radio","muted":false}]})",
                     "missing_field");
    expectBadRequest(R"({"outputs":[{"id":"toslink","muted":true},)"
                     R"({"id":"toslink","muted":false}]})",
                     "missing_field");
}

// uses-cert: stamp GOLD 0999-3F63-88DD-D270
TEST(MixerApi, ARefusedCommandAsksNothing)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(
        rig.endpoint.handle(requestOf(HttpMethod::Get)));
    api_test::expectForbidden(
        put(rig, R"({"inputs":[{"id":"radio","muted":true}]})"));
    api_test::expectNotServed(rig.endpoint, HttpMethod::Post);
    EXPECT_EQ(rig.mixer.applied, 0);
    EXPECT_EQ(rig.meters.reads, 0);
}

// uses-cert: stamp GOLD 698A-E7B3-2F2E-120E
TEST(MixerApi, ANumberThatIsNotFiniteIsNotALevel)
{
    using Limits = std::numeric_limits<double>;
    for (const double db : {Limits::quiet_NaN(), Limits::infinity(),
                            -Limits::infinity()}) {
        const auto level = api::mixerLevelOf({db});

        ASSERT_FALSE(level) << db;
        EXPECT_EQ(level.error(), api::ApiError::OutOfRange) << db;
    }
}

// The reader takes only the numbers of JSON: no text gives NaN or infinity.
// uses-cert: stamp GOLD 1110-B3C7-459A-F2EB
TEST(MixerApi, ATextCannotCarryANumberThatIsNotFinite)
{
    for (const std::string text : {"NaN", "Infinity", "-Infinity", "-nan"}) {
        expectBadRequest(R"({"inputs":[{"id":"radio","level_db":)" + text +
                             "}]}",
                         "invalid_json");
    }
    expectBadRequest(R"({"inputs":[{"id":"radio","level_db":1e400}]})",
                     "missing_field");
}

// NOLINTNEXTLINE
// uses-cert: stamp GOLD D01E-7387-F569-F0C0
TEST(MixerApi, AHeldSoundIs409SoundHeldWithItsReason)
{
    Rig rig;
    rig.meters.bars = api_test::sampleVu();
    rig.mixer.refusal = dsp::MixerRefusal::HeldOta;

    const auto response =
        put(rig, R"({"inputs":[{"id":"radio","muted":false}]})");

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
        std::string{R"({"error":"sound_held","reason":"ota","mixer":)"}
            + kMixer + "}");
}
