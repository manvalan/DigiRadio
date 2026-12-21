// uses-cert: stamp-file GOLD 134C-EF3C-0A70-45BF
/// @file
/// GET and PUT /api/audio/profile.

#include <array>
#include <string>

#include <gtest/gtest.h>

#include "api/audio_codec.hpp"
#include "api/audio_endpoint.hpp"
#include "audio_test_profile.hpp"
#include "endpoint_test_support.hpp"
#include "fake_audio_control.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;

/// The fakes and the endpoint over them.
// uses-cert: stamp GOLD E0B0-A573-3CD7-4CD8
class AudioProfileEndpointTest : public ::testing::Test {
protected:
    api_test::FakeAudioControl audio;
    api_test::FakeCommandGate gate;
    api::AudioProfileEndpoint endpoint{audio, gate};

    /// A body the app could send: the profile the port holds.
    // uses-cert: stamp GOLD B58F-22D7-3152-C594
    std::string goodBody() const
    {
        return api::serializeAudioProfile(api_test::factoryProfile());
    }

    /// The answer to a PUT of a body.
    // uses-cert: stamp GOLD 2C35-AC17-0AF2-95AB
    boot::HttpResponse put(const std::string &body)
    {
        return endpoint.handle(requestOf(HttpMethod::Put, body));
    }

    /// The answer to a GET.
    // uses-cert: stamp GOLD 9A3B-F812-364D-D9CC
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }
};

/// GET answers the profile of the port and changes nothing.
// uses-cert: stamp GOLD 0B4C-DA68-C7F2-C58C
TEST_F(AudioProfileEndpointTest, GetAnswersTheProfile)
{
    audio.current = api_test::factoryProfile();

    const auto response = get();

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, goodBody());
    EXPECT_EQ(gate.asked, commands::CommandId::AudioRead);
    EXPECT_EQ(audio.calls.reads, 1U);
    EXPECT_EQ(audio.calls.mutations, 0U);
}

/// PUT applies the whole profile once and answers "saved".
// uses-cert: stamp GOLD 33E3-252D-7101-4B04
TEST_F(AudioProfileEndpointTest, PutAppliesTheProfile)
{
    const auto response = put(goodBody());

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"saved"})");
    ASSERT_TRUE(audio.calls.applied.has_value());
    // "locked" is sent to the app and never read back from it.
    api::AudioProfileView expected = api_test::factoryProfile();
    expected.eq.front().locked = false;
    EXPECT_EQ(api::serializeAudioProfile(*audio.calls.applied),
              api::serializeAudioProfile(expected));
    EXPECT_EQ(gate.asked, commands::CommandId::AudioWrite);
    EXPECT_EQ(audio.calls.mutations, 1U);
}

/// Bad bodies are refused with the legacy tokens, and nothing is applied.
// uses-cert: stamp GOLD FB1A-AB4D-C88B-949F
TEST_F(AudioProfileEndpointTest, BadBodiesAreRefused)
{
    const auto unreadable = put("nonsense");
    const auto incomplete = put(R"({"active_source":"radio"})");
    const auto unknown = put(R"({"active_source":"tape"})");

    EXPECT_EQ(unreadable.status, boot::HttpStatus::BadRequest);
    EXPECT_EQ(unreadable.body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_EQ(incomplete.status, boot::HttpStatus::BadRequest);
    EXPECT_EQ(incomplete.body,
              R"({"status":"error","reason":"missing_field"})");
    EXPECT_EQ(unknown.body,
              R"({"status":"error","reason":"missing_field"})");
    EXPECT_EQ(audio.calls.mutations, 0U);
}

/// Every failure of the port has its row, for both methods.
// uses-cert: stamp GOLD F37B-CA14-5BC3-BC47
TEST_F(AudioProfileEndpointTest, EveryPortFailureIsAnswered)
{
    for (const api::PortFailure failure : api_test::kAllFailures) {
        audio.failure = failure;

        api_test::expectFailure(get(), api::PortDomain::Audio, failure);
        api_test::expectFailure(put(goodBody()), api::PortDomain::Audio,
                                failure);
    }
}

/// Only GET and PUT are served.
// uses-cert: stamp GOLD 99F8-5D5B-C28C-19D4
TEST_F(AudioProfileEndpointTest, PostIsNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Post);
    EXPECT_EQ(audio.calls.reads, 0U);
    EXPECT_EQ(audio.calls.mutations, 0U);
}

/// A refused command never reaches the port.
// uses-cert: stamp GOLD 6A01-D63C-C905-742C
TEST_F(AudioProfileEndpointTest, DeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(get());
    api_test::expectForbidden(put(goodBody()));
    EXPECT_EQ(audio.calls.reads, 0U);
    EXPECT_EQ(audio.calls.mutations, 0U);
}

}  // namespace
