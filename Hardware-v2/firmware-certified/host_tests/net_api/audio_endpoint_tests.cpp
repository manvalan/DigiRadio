// uses-cert: stamp-file GOLD C1BF-AF7D-D446-2E1F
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
// uses-cert: stamp GOLD 3E7D-B928-8C80-91E4
class AudioProfileEndpointTest : public ::testing::Test {
protected:
    api_test::FakeAudioControl audio;
    api_test::FakeCommandGate gate;
    api::AudioProfileEndpoint endpoint{audio, gate};

    /// A body the app could send: the profile the port holds.
    // uses-cert: stamp GOLD FC33-0827-32DA-8494
    std::string goodBody() const
    {
        return api::serializeAudioProfile(api_test::factoryProfile());
    }

    /// The answer to a PUT of a body.
    // uses-cert: stamp GOLD 0831-EF35-7DAF-6405
    boot::HttpResponse put(const std::string &body)
    {
        return endpoint.handle(requestOf(HttpMethod::Put, body));
    }

    /// The answer to a GET.
    // uses-cert: stamp GOLD 34F1-3EC8-A8D5-EC7A
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }
};

/// GET answers the profile of the port and changes nothing.
// uses-cert: stamp GOLD B274-BDD0-6F0A-2003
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
// uses-cert: stamp GOLD 5D6F-1752-960F-A4F1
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
// uses-cert: stamp GOLD DF4A-3971-152B-C0D8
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
// uses-cert: stamp GOLD E33A-69A8-CD95-23B3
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
// uses-cert: stamp GOLD 8229-717F-8548-190D
TEST_F(AudioProfileEndpointTest, PostIsNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Post);
    EXPECT_EQ(audio.calls.reads, 0U);
    EXPECT_EQ(audio.calls.mutations, 0U);
}

/// A refused command never reaches the port.
// uses-cert: stamp GOLD EA72-10C9-AE81-661E
TEST_F(AudioProfileEndpointTest, DeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(get());
    api_test::expectForbidden(put(goodBody()));
    EXPECT_EQ(audio.calls.reads, 0U);
    EXPECT_EQ(audio.calls.mutations, 0U);
}

/// A write refused by a held sound answers 409 with the reason.
// uses-cert: stamp GOLD DD3B-F38A-FC51-1BE8
TEST_F(AudioProfileEndpointTest, AHeldSoundAnswersConflictWithTheReason)
{
    const auto held = std::to_array<std::pair<api::PortFailure, std::string>>({
        {api::PortFailure::HeldStopping, "stopping"},
        {api::PortFailure::HeldSleepFade, "sleep_fade"},
        {api::PortFailure::HeldDspDownload, "dsp_download"},
        {api::PortFailure::HeldOta, "ota"},
        {api::PortFailure::HeldRestart, "restart_pending"},
        {api::PortFailure::HeldStandby, "standby"}});
    for (const auto &[failure, reason] : held) {
        audio.failure = failure;

        const auto response = put(goodBody());

        EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
        EXPECT_EQ(response.body,
            R"({"error":"sound_held","reason":")" + reason + R"("})");
    }
}

}  // namespace
