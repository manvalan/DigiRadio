// uses-cert: stamp-file GOLD 65AF-A698-88CB-5B36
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
// uses-cert: stamp GOLD 3206-D9FC-AD40-7A04
struct Post {
    boot::IEndpoint *endpoint;
    const char *body;
};

/// The fakes and the three endpoints over them.
// uses-cert: stamp GOLD 8598-E4AE-FEB4-CE96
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
    // uses-cert: stamp GOLD 4A41-6916-7000-47CC
    auto posts()
    {
        return std::to_array<Post>(
            {{&tune, kTuneBody}, {&play, kPlayBody}, {&seek, kSeekBody}});
    }

    /// The reason answered to a body.
    // uses-cert: stamp GOLD 5523-3062-9382-4329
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
// uses-cert: stamp GOLD 4B87-6211-A1D7-6600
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
// uses-cert: stamp GOLD C3A9-6B43-B195-A4DC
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
// uses-cert: stamp GOLD F9B9-B1F3-1DE8-4B7A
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
// uses-cert: stamp GOLD F551-3427-140A-5C20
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
// uses-cert: stamp GOLD B98C-19D0-7A13-F626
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
// uses-cert: stamp GOLD 3996-CBDA-4090-E83B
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
// uses-cert: stamp GOLD 0807-B501-3061-C6E4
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
// uses-cert: stamp GOLD C8ED-D28C-668D-0C9B
TEST_F(TunerCommandEndpointTest, OtherMethodsAreNotServed)
{
    for (const auto &[endpoint, body] : posts()) {
        api_test::expectNotServed(*endpoint, HttpMethod::Get);
        api_test::expectNotServed(*endpoint, HttpMethod::Put);
    }
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// A refused command never reaches the port.
// uses-cert: stamp GOLD 19A9-E2F1-9DBE-A986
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
// uses-cert: stamp GOLD E2D6-8E4C-63E5-BA1F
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
// uses-cert: stamp GOLD 4E27-A112-2CB8-3090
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
// uses-cert: stamp GOLD 3F5D-7276-F219-847B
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
// uses-cert: stamp GOLD F71D-7CF2-A84A-69F0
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
// uses-cert: stamp GOLD C3AF-E794-0AD0-C92B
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
// uses-cert: stamp GOLD E840-A01E-EFAA-728F
TEST_F(TunerCommandEndpointTest, ACommandThatRanIsListened)
{
    static_cast<void>(tune.handle(requestOf(HttpMethod::Post, kTuneBody)));
    static_cast<void>(play.handle(requestOf(HttpMethod::Post, kPlayBody)));

    EXPECT_EQ(listen.start.calls.starts, 2U);
    EXPECT_EQ(listen.start.calls.listens, 2U);
    EXPECT_EQ(listen.start.calls.channel, commands::Channel::Http);
}

/// A command the tuner refused is not listened.
// uses-cert: stamp GOLD 353C-7B27-3B6A-542F
TEST_F(TunerCommandEndpointTest, AFailedCommandIsNotListened)
{
    tuner.failure = api::PortFailure::Rejected;

    static_cast<void>(tune.handle(requestOf(HttpMethod::Post, kTuneBody)));
    static_cast<void>(play.handle(requestOf(HttpMethod::Post, kPlayBody)));

    EXPECT_EQ(listen.start.calls.listens, 0U);
}

/// A bad body is refused before the analog side is asked.
// uses-cert: stamp GOLD 88CB-BBDA-0961-D7CC
TEST_F(TunerCommandEndpointTest, ABadBodyDoesNotStart)
{
    expectRefused(tune, "", "invalid_json");
    expectRefused(play, "", "invalid_json");

    EXPECT_EQ(listen.start.calls.starts, 0U);
}

/// A channel that may not switch on keeps the answer of a tuner off.
// uses-cert: stamp GOLD F991-AFE3-5C58-C2F2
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
// uses-cert: stamp GOLD 149C-CC47-D881-EF04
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
