// uses-cert: stamp-file GOLD 1154-EFE8-6078-A1C3
/// @file
/// POST /api/tuner/tune, /api/tuner/play and /api/tuner/seek.

#include <array>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "api/tuner_codec.hpp"
#include "api/long_constants.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_listen_start.hpp"
#include "fake_tuner_control.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;

constexpr const char *kTuneBody =
    R"({"band":"fm","frequency_khz":101500})";
constexpr const char *kPlayBody = R"({"service_id":42,"component_id":7})";
constexpr const char *kSeekBody = R"({"direction":"down"})";

/// An endpoint and a body it accepts.
// uses-cert: stamp GOLD 8A93-90C1-1FE5-440E
struct Post {
    boot::IEndpoint *endpoint;
    const char *body;
};

/// The fakes and the three endpoints over them.
// uses-cert: stamp GOLD 534A-B577-2F95-5D6D
class TunerCommandEndpointTest : public ::testing::Test {
protected:
    api_test::FakeTunerControl tuner;
    api_test::FakeCommandGate gate;
    api_test::ListenWorld listen;
    api::TunerTuneEndpoint tune{tuner, gate, listen.ports};
    api::TunerPlayEndpoint play{tuner, gate, listen.ports};
    api::TunerSeekEndpoint longSeek{tuner, gate};
    api_test::LongAsEndpoint seek{longSeek};

    /// Every endpoint with a body it accepts.
    // uses-cert: stamp GOLD 86AC-7C3C-02F2-A018
    auto posts()
    {
        return std::to_array<Post>(
            {{&tune, kTuneBody}, {&play, kPlayBody}, {&seek, kSeekBody}});
    }

    /// The reason answered to a body.
    // uses-cert: stamp GOLD 0FEC-6B54-D407-586C
    void expectRefused(boot::IEndpoint &endpoint, const char *body,
                       const std::string &reason)
    {
        const auto response =
            endpoint.handle(requestOf(HttpMethod::Post, body));

        EXPECT_EQ(response.status, boot::HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":")" + reason + R"("})")
            << body;
    }
};

/// Tune passes the request on and answers the state after it.
// uses-cert: stamp GOLD D340-6BDF-3C60-50DE
TEST_F(TunerCommandEndpointTest, TuneAnswersTheStatus)
{
    tuner.view.booted = true;

    const auto response =
        tune.handle(requestOf(HttpMethod::Post, kTuneBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeTunerStatus(tuner.view));
    ASSERT_TRUE(tuner.calls.tune.has_value());
    EXPECT_EQ(tuner.calls.tune->frequencyKhz, api_test::kFmKhz);
    EXPECT_EQ(gate.asked, commands::CommandId::RadioControl);
    EXPECT_EQ(tuner.calls.mutations, 1U);
}

/// Play passes the identifiers on and answers "playing".
// uses-cert: stamp GOLD CC4C-7E33-DCFA-2DB8
TEST_F(TunerCommandEndpointTest, PlayAnswersPlaying)
{
    const auto response =
        play.handle(requestOf(HttpMethod::Post, kPlayBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"playing"})");
    ASSERT_TRUE(tuner.calls.play.has_value());
    EXPECT_EQ(tuner.calls.play->serviceId, api_test::kServiceId);
    EXPECT_EQ(tuner.calls.play->componentId, api_test::kComponentId);
    EXPECT_EQ(gate.asked, commands::CommandId::RadioControl);
}

/// Seek passes the direction on and answers the frequency reached.
// uses-cert: stamp GOLD E71E-1033-316B-16C8
TEST_F(TunerCommandEndpointTest, SeekAnswersTheFrequency)
{
    tuner.sought = core::Frequency<core::kHz>{api_test::kFmKhz};

    const auto response =
        seek.handle(requestOf(HttpMethod::Post, kSeekBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"frequency_khz":101500})");
    EXPECT_EQ(tuner.calls.seek, api::SeekDirection::Down);
    EXPECT_EQ(gate.asked, commands::CommandId::RadioControl);
    ASSERT_EQ(tuner.seekDeadlines.size(), 1U);
    EXPECT_EQ(tuner.seekDeadlines.front(), api::kSeekDeadline);
}

/// No station by the deadline is 409 tune_failed, as the legacy firmware.
// uses-cert: stamp GOLD 4C15-23E3-54B2-6E66
TEST_F(TunerCommandEndpointTest, ASeekPastItsDeadlineIsTuneFailed)
{
    tuner.failure = api::PortFailure::TuneFailed;

    const auto response =
        seek.handle(requestOf(HttpMethod::Post, kSeekBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"tune_failed"})");
}

/// A refused seek is answered at once, without the tuner.
// uses-cert: stamp GOLD 4452-8950-5C6E-758C
TEST_F(TunerCommandEndpointTest, ARefusedSeekIsStoppedBeforeTheWorker)
{
    const auto refused =
        longSeek.refusal(requestOf(HttpMethod::Post, "{"));

    ASSERT_TRUE(refused.has_value());
    EXPECT_EQ(refused->status, boot::HttpStatus::BadRequest);
    EXPECT_FALSE(longSeek.refusal(requestOf(HttpMethod::Post, kSeekBody)));
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// Bad bodies are refused with the legacy tokens, without a command.
// uses-cert: stamp GOLD 483A-6A75-3C88-D198
TEST_F(TunerCommandEndpointTest, BadBodiesAreRefused)
{
    expectRefused(tune, "", "invalid_json");
    expectRefused(tune, R"({"band":"fm"})", "invalid_json");
    expectRefused(play, "nonsense", "invalid_json");
    expectRefused(play, R"({"service_id":1})", "invalid_json");
    expectRefused(seek, "{", "invalid_json");
    expectRefused(seek, R"({"direction":"left"})", "invalid_json");
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// Every failure of the port has its row, for the three commands.
// uses-cert: stamp GOLD B932-329F-D80C-BC9A
TEST_F(TunerCommandEndpointTest, EveryPortFailureIsAnswered)
{
    for (const api::PortFailure failure : api_test::kAllFailures) {
        tuner.failure = failure;
        for (const auto &[endpoint, body] : posts()) {
            api_test::expectFailure(
                endpoint->handle(requestOf(HttpMethod::Post, body)),
                api::PortDomain::Tuner, failure);
        }
    }
}

/// Only POST is served.
// uses-cert: stamp GOLD 4B30-9C53-137A-1CAE
TEST_F(TunerCommandEndpointTest, OtherMethodsAreNotServed)
{
    for (const auto &[endpoint, body] : posts()) {
        api_test::expectNotServed(*endpoint, HttpMethod::Get);
        api_test::expectNotServed(*endpoint, HttpMethod::Put);
    }
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// A refused command never reaches the port.
// uses-cert: stamp GOLD F6F3-A521-847F-D675
TEST_F(TunerCommandEndpointTest, DeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    for (const auto &[endpoint, body] : posts()) {
        api_test::expectForbidden(
            endpoint->handle(requestOf(HttpMethod::Post, body)));
    }
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// The answer of a command that waits for the analog side.
constexpr const char *kStartingBody = R"({"status":"starting"})";

/// With the analog side off, a tune powers it on and keeps the frequency.
// uses-cert: stamp GOLD 5217-04BE-ACBB-1DB0
TEST_F(TunerCommandEndpointTest, ATuneWithTheAnalogOffAnswersStarting)
{
    listen.start.answer = api::ListenStart::Starting;

    const auto response =
        tune.handle(requestOf(HttpMethod::Post, kTuneBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Accepted);
    EXPECT_EQ(response.body, kStartingBody);
    EXPECT_EQ(tuner.calls.mutations, 0U);
    const svc::TuneTarget asked{core::Frequency<core::kHz>{api_test::kFmKhz}};
    EXPECT_EQ(listen.start.calls.target, asked);
    EXPECT_EQ(listen.start.calls.channel, commands::Channel::Http);
    EXPECT_EQ(listen.start.calls.listens, 0U);
}

/// A DAB tune keeps the ensemble, without a service.
// uses-cert: stamp GOLD 7003-86F1-EBE2-435F
TEST_F(TunerCommandEndpointTest, ADabTuneKeepsTheEnsemble)
{
    listen.start.answer = api::ListenStart::Starting;

    static_cast<void>(
        tune.handle(requestOf(HttpMethod::Post,
                                 std::string(api_test::kAppTuneDab))));

    ASSERT_TRUE(listen.start.calls.target.has_value());
    const auto *dab =
        std::get_if<svc::DabTarget>(&*listen.start.calls.target);
    ASSERT_NE(dab, nullptr);
    EXPECT_EQ(dab->channel.index().value(), api_test::kDabIndex);
    EXPECT_FALSE(dab->serviceId.has_value());
}

/// With the analog side off, a play resumes the last station.
// uses-cert: stamp GOLD A2FC-AAE0-3CF4-A196
TEST_F(TunerCommandEndpointTest, APlayWithTheAnalogOffResumesTheLast)
{
    listen.start.answer = api::ListenStart::Starting;

    const auto response =
        play.handle(requestOf(HttpMethod::Post, kPlayBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Accepted);
    EXPECT_EQ(response.body, kStartingBody);
    EXPECT_EQ(listen.start.calls.starts, 1U);
    EXPECT_FALSE(listen.start.calls.target.has_value());
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// A refused power-on answers as POST /api/analog/on, without the tuner.
// uses-cert: stamp GOLD 6646-45F4-1C31-884F
TEST_F(TunerCommandEndpointTest, ARefusedStartAnswersAsTheAnalogRoute)
{
    listen.start.answer =
        std::unexpected(platform::PlatformError::BatteryCritical);

    for (boot::IEndpoint *endpoint : {static_cast<boot::IEndpoint *>(&tune),
             static_cast<boot::IEndpoint *>(&play)}) {
        const auto response = endpoint->handle(requestOf(HttpMethod::Post,
            endpoint == &tune ? kTuneBody : kPlayBody));
        EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"battery_critical"})");
    }
    EXPECT_EQ(tuner.calls.mutations, 0U);
    EXPECT_EQ(listen.start.calls.listens, 0U);
}

/// A start refused for a pending restart answers 409 restart_pending.
// uses-cert: stamp GOLD B700-5D04-7136-1AF4
TEST_F(TunerCommandEndpointTest, APendingRestartAnswersRestartPending)
{
    listen.start.answer =
        std::unexpected(platform::PlatformError::RestartPending);

    const auto response =
        tune.handle(requestOf(HttpMethod::Post, kTuneBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"restart_pending"})");
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// A command run with the analog side on is listened over HTTP, once.
// uses-cert: stamp GOLD CAA9-4F8A-AA6C-23AE
TEST_F(TunerCommandEndpointTest, ACommandThatRanIsListened)
{
    static_cast<void>(tune.handle(requestOf(HttpMethod::Post, kTuneBody)));
    static_cast<void>(play.handle(requestOf(HttpMethod::Post, kPlayBody)));

    EXPECT_EQ(listen.start.calls.starts, 2U);
    EXPECT_EQ(listen.start.calls.listens, 2U);
    EXPECT_EQ(listen.start.calls.channel, commands::Channel::Http);
}

/// A command the tuner refused is not listened.
// uses-cert: stamp GOLD 3CC2-BCCA-5C8B-B8A2
TEST_F(TunerCommandEndpointTest, AFailedCommandIsNotListened)
{
    tuner.failure = api::PortFailure::Rejected;

    static_cast<void>(tune.handle(requestOf(HttpMethod::Post, kTuneBody)));
    static_cast<void>(play.handle(requestOf(HttpMethod::Post, kPlayBody)));

    EXPECT_EQ(listen.start.calls.listens, 0U);
}

/// A bad body is refused before the analog side is asked.
// uses-cert: stamp GOLD 350B-68BA-688C-8813
TEST_F(TunerCommandEndpointTest, ABadBodyDoesNotStart)
{
    expectRefused(tune, "", "invalid_json");
    expectRefused(play, "", "invalid_json");

    EXPECT_EQ(listen.start.calls.starts, 0U);
}

/// A channel that may not switch on keeps the answer of a tuner off.
// uses-cert: stamp GOLD 256D-4B36-C5C0-89E7
TEST_F(TunerCommandEndpointTest, ADeniedStartAnswersAnalogOff)
{
    listen.start.answer = std::unexpected(platform::PlatformError::Denied);

    const auto response =
        tune.handle(requestOf(HttpMethod::Post, kTuneBody));

    EXPECT_EQ(response.status, boot::HttpStatus::ServiceUnavailable);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"analog_off"})");
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// Without AnalogOn the command goes on as before and is not listened.
// uses-cert: stamp GOLD 37A8-10B3-E09B-A88F
TEST_F(TunerCommandEndpointTest, WithoutAnalogOnTheCommandGoesOnAsBefore)
{
    listen.gate.answer = commands::Verdict::Denied;

    const auto response =
        play.handle(requestOf(HttpMethod::Post, kPlayBody));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(listen.gate.asked, commands::CommandId::AnalogOn);
    EXPECT_EQ(listen.start.calls.starts, 0U);
    EXPECT_EQ(listen.start.calls.listens, 0U);
}

}  // namespace
