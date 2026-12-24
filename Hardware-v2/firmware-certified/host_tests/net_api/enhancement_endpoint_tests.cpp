// uses-cert: stamp-file GOLD AC9D-D695-7367-5167
/// @file
/// POST /api/audio/stereo-enhance, bass-enhance, beep and reset.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/enhancement_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_enhancement_control.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kSaved[] = R"({"status":"saved"})";
constexpr char kDspFailed[] = R"({"status":"error","reason":"dsp_failed"})";

/// Bodies the legacy firmware answers missing_field to.
constexpr auto kMissingLevel = std::to_array<const char*>(
    {"{}", R"({"level":101})", R"({"level":-1})", R"({"level":"5"})",
     R"({"level":1.5})"});

/// The endpoints over their fakes.
// uses-cert: stamp GOLD D9A6-7273-54D4-B060
struct Rig {
    api_test::FakeEnhancementControl port;
    api_test::FakeCommandGate gate;
    api::EnhanceEndpoint stereo{port, gate, api::EnhanceKind::Stereo};
    api::EnhanceEndpoint bass{port, gate, api::EnhanceKind::Bass};
    api::BeepEndpoint beep{port, gate};
    api::AudioResetEndpoint reset{port, gate};
};

/// Sends a POST with the body.
// uses-cert: stamp GOLD AFB7-3782-64A6-EB2E
boot::HttpResponse post(boot::IEndpoint& endpoint, const std::string& body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

/// The level of a whole number that is in range.
// uses-cert: stamp GOLD 6384-55F6-C36F-C64C
api::EnhanceLevel levelOf(const char* body)
{
    return *api::EnhanceLevel::make(
        static_cast<std::uint8_t>(std::stoi(body)));
}

}  // namespace

// uses-cert: stamp GOLD FE7D-A665-4D15-62CB
TEST(EnhanceApi, EachInstanceSetsItsOwnEffectAndAnswersSaved)
{
    Rig rig;
    EXPECT_EQ(post(rig.stereo, R"({"level":0})").body, kSaved);
    EXPECT_EQ(post(rig.bass, R"({"level":100})").status, HttpStatus::Ok);

    ASSERT_EQ(rig.port.levels.size(), 2U);
    EXPECT_EQ(rig.port.levels.front().first, api::EnhanceKind::Stereo);
    EXPECT_EQ(rig.port.levels.front().second, levelOf("0"));
    EXPECT_EQ(rig.port.levels.back().first, api::EnhanceKind::Bass);
    EXPECT_EQ(rig.port.levels.back().second, levelOf("100"));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioWrite);
}

// uses-cert: stamp GOLD BCBD-1AB2-6940-ECF0
TEST(EnhanceApi, ABodyWithoutAUsableLevelIsMissingField)
{
    Rig rig;
    for (const char* body : kMissingLevel) {
        const auto response = post(rig.stereo, body);
        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"missing_field"})") << body;
    }
    EXPECT_EQ(post(rig.stereo, "x").body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.port.levels.empty());
}

// uses-cert: stamp GOLD 8944-2202-8C45-A929
TEST(BeepApi, TheFlagSwitchesTheToneAndAnswersSaved)
{
    Rig rig;
    EXPECT_EQ(post(rig.beep, R"({"enabled":true})").body, kSaved);
    EXPECT_EQ(post(rig.beep, R"({"enabled":false})").body, kSaved);

    const std::vector wanted{api::BeepState::On, api::BeepState::Off};
    EXPECT_EQ(rig.port.beeps, wanted);
}

// uses-cert: stamp GOLD 13AC-738E-04E7-A4E2
TEST(BeepApi, AFlagThatIsNotBooleanIsMissingField)
{
    Rig rig;
    const auto response = post(rig.beep, R"({"enabled":1})");

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"missing_field"})");
    EXPECT_TRUE(rig.port.beeps.empty());
}

// uses-cert: stamp GOLD 2706-A295-8DCA-F327
TEST(AudioResetApi, TheBodyIsNotReadAndTheFactoryProfileIsAsked)
{
    Rig rig;
    EXPECT_EQ(post(rig.reset, "{}").body, kSaved);
    EXPECT_EQ(rig.port.resets, 1);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioWrite);
}

// uses-cert: stamp GOLD 17D0-4B8B-7074-58B9
TEST(EnhanceApi, ARefusedDspIsDspFailedAndOtherFailuresKeepTheirRow)
{
    Rig rig;
    rig.port.failure = api::PortFailure::Rejected;
    EXPECT_EQ(post(rig.beep, R"({"enabled":true})").body, kDspFailed);
    EXPECT_EQ(post(rig.reset, "").status, HttpStatus::InternalError);

    for (const api::PortFailure failure :
         {api::PortFailure::AnalogOff, api::PortFailure::StoreFailed}) {
        rig.port.failure = failure;
        api_test::expectFailure(post(rig.bass, R"({"level":5})"),
                                api::PortDomain::Audio, failure);
    }
}

// uses-cert: stamp GOLD F2BD-8834-3429-0541
TEST(EnhanceApi, ARefusedCommandAndAGetReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.stereo, HttpMethod::Get);
    api_test::expectNotServed(rig.beep, HttpMethod::Get);
    api_test::expectNotServed(rig.reset, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;
    api_test::expectForbidden(post(rig.stereo, R"({"level":1})"));
    api_test::expectForbidden(post(rig.beep, R"({"enabled":true})"));
    api_test::expectForbidden(post(rig.reset, ""));
    EXPECT_TRUE(rig.port.levels.empty());
    EXPECT_TRUE(rig.port.beeps.empty());
    EXPECT_EQ(rig.port.resets, 0);
}
