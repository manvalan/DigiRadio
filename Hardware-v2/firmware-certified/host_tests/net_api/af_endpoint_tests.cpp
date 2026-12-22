// uses-cert: stamp-file GOLD 714D-4AB2-013B-54DD
/// @file
/// GET and POST /api/tuner/af.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "af_test_values.hpp"
#include "api/af_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_af_follow.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;

// uses-cert: stamp GOLD 85C9-FB57-4093-5052
radio::FmFrequency fm(core::Frequency<core::kHz> khz)
{
    return radio::FmFrequency::make(khz).value();
}

// uses-cert: stamp GOLD A838-4C54-14D2-4E88
class AfEndpointTest : public ::testing::Test {
protected:
    api_test::FakeAfFollow follow;
    api_test::FakeCommandGate gate;
    api::AfFollowEndpoint endpoint{follow, gate};

    // uses-cert: stamp GOLD ED93-359D-F05C-6F93
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get, ""));
    }

    // uses-cert: stamp GOLD CBD0-11E3-B7CE-0D9C
    boot::HttpResponse post(const char* body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }

    // uses-cert: stamp GOLD 11CC-1A6A-3421-DECC
    void expectRefused(const char* body, const std::string& reason)
    {
        const auto response = post(body);

        EXPECT_EQ(response.status, boot::HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":")" + reason + R"("})")
            << body;
        EXPECT_EQ(follow.mutations, 0U) << body;
    }
};

// uses-cert: stamp GOLD FA20-679F-2FB2-DB24
TEST_F(AfEndpointTest, AnswersTheDefaultsWithoutALastChange)
{
    const auto response = get();

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"enabled":false,"hunts":0,"switches":0,"dab_hunts":0,)"
              R"("dab_switches":0,"dab_return_min":10,)"
              R"("on_fm_fallback":false,"dab_returns":0})");
    EXPECT_EQ(gate.asked, commands::CommandId::RadioRead);
    EXPECT_EQ(follow.mutations, 0U);
}

// uses-cert: stamp GOLD 9664-8639-B2C6-078F
TEST_F(AfEndpointTest, AnswersTheLastChangeAndTheFallback)
{
    follow.current.stats.counters.hunts = api_test::kAfHunts;
    follow.current.stats.counters.switches = api_test::kAfSwitches;
    follow.current.stats.last =
        radio::FmHop{fm(api_test::kAfFrom), fm(api_test::kAfTo)};
    follow.current.stats.fallback = radio::FallbackState::OnFmFallback;

    const std::string body = get().body;

    EXPECT_NE(body.find(R"("hunts":7,"switches":3,)"
                        R"("last_from_khz":98000,"last_to_khz":99500)"),
              std::string::npos);
    EXPECT_NE(body.find(R"("on_fm_fallback":true)"), std::string::npos);
}

// uses-cert: stamp GOLD F522-1843-CBC2-3E6B
TEST_F(AfEndpointTest, AppliesWhatTheBodyNamesAndAnswersLikeGet)
{
    const auto response = post(R"({"enabled":true})");

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(gate.asked, commands::CommandId::RadioControl);
    EXPECT_EQ(response.body, get().body);
    ASSERT_TRUE(follow.applied.has_value());
    EXPECT_EQ(follow.applied->follow, radio::AfFollow::Enabled);
    EXPECT_FALSE(follow.applied->back.has_value());
}

// uses-cert: stamp GOLD 2517-0989-B50D-5F1C
TEST_F(AfEndpointTest, AppliesTheMinutesAlone)
{
    EXPECT_EQ(post(R"({"dab_return_min":30})").status,
              boot::HttpStatus::Ok);

    ASSERT_TRUE(follow.applied.has_value());
    EXPECT_FALSE(follow.applied->follow.has_value());
    ASSERT_TRUE(follow.applied->back.has_value());
    EXPECT_EQ(follow.applied->back->minutes(), api_test::kAfMinutes);
}

// uses-cert: stamp GOLD BDA3-D944-184F-35A1
TEST_F(AfEndpointTest, RefusesABodyThatNamesNothing)
{
    expectRefused("{}", "missing_field");
}

// uses-cert: stamp GOLD 212C-4E7C-3954-4146
TEST_F(AfEndpointTest, RefusesWhatCannotBeTaken)
{
    constexpr std::array bodies{
        "", "nonsense", R"({"enabled":1})", R"({"dab_return_min":121})",
        R"({"dab_return_min":"5"})",
        R"({"enabled":true,"dab_return_min":-1})"};

    for (const char* body : bodies) {
        expectRefused(body, "invalid_json");
    }
}

// uses-cert: stamp GOLD 3543-0D1E-E7F2-A639
TEST_F(AfEndpointTest, AFailedStoreIsAnswered)
{
    follow.failure = api::PortFailure::StoreFailed;

    const auto response = post(R"({"enabled":true})");

    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"store_failed"})");
}

// uses-cert: stamp GOLD 6396-45F4-7739-FD78
TEST_F(AfEndpointTest, AnAbsentTunerIsUnavailable)
{
    follow.failure = api::PortFailure::Unavailable;

    EXPECT_EQ(get().status, boot::HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD E145-0C9E-9E6B-2FC4
TEST_F(AfEndpointTest, ARefusedCommandChangesNothing)
{
    gate.answer = commands::Verdict::Denied;

    EXPECT_EQ(post(R"({"enabled":true})").status,
              boot::HttpStatus::Forbidden);
    EXPECT_EQ(follow.mutations, 0U);
}

}  // namespace
