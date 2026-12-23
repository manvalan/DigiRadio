// uses-cert: stamp-file GOLD 7BA7-1E44-B8AE-F742
/// @file
/// POST /api/fs/format over a fake port.

#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "api/fs_format_endpoint.hpp"
#include "endpoint_test_support.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr std::string_view kConfirmed = R"({"confirm":"erase-filesystem"})";

/// Port that records the command it got.
// uses-cert: stamp GOLD 4691-0F30-7394-A242
class FakeFsControl final : public api::IFsControl {
public:
    // uses-cert: stamp GOLD 4976-A042-34D2-BE42
    [[nodiscard]] std::expected<void, api::PortFailure> requestFormat(
        const platform::ExplicitCommand& command) override
    {
        source.emplace(command.source());
        return answer;
    }

    std::optional<platform::CommandSource> source;
    std::expected<void, api::PortFailure> answer{};
};

// uses-cert: stamp GOLD 5748-224B-00BC-6B21
class FsFormatEndpointTest : public ::testing::Test {
protected:
    FakeFsControl port;
    api_test::FakeCommandGate gate;
    commands::CommandDispatcher dispatcher;
    api::FsFormatEndpoint endpoint{port, gate, dispatcher};

    // uses-cert: stamp GOLD 31C6-E39F-FC1A-B1F7
    boot::HttpResponse post(std::string_view body)
    {
        return endpoint.handle(
            requestOf(HttpMethod::Post, std::string(body)));
    }
};

// uses-cert: stamp GOLD C43E-0F3A-5D86-D803
TEST_F(FsFormatEndpointTest, TheConfirmedRequestIsAcceptedAsHttp)
{
    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"accepted"})");
    EXPECT_EQ(gate.asked, commands::CommandId::FsFormat);
    EXPECT_EQ(port.source, platform::CommandSource::Http);
}

// uses-cert: stamp GOLD 68D9-F1CA-5F21-77BD
TEST_F(FsFormatEndpointTest, AMissingOrWrongWordNeverReachesThePort)
{
    for (const std::string_view body :
         {"{}", R"({"confirm":"erase-stations"})", R"({"confirm":true})"}) {
        const auto response = post(body);
        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"not_confirmed"})");
    }
    EXPECT_EQ(post("").status, HttpStatus::BadRequest);
    EXPECT_FALSE(port.source.has_value());
}

// uses-cert: stamp GOLD D075-7832-3DDE-179C
TEST_F(FsFormatEndpointTest, ARefusalOfThePortIsAConflictOrUnavailable)
{
    port.answer = std::unexpected{api::PortFailure::Rejected};
    EXPECT_EQ(post(kConfirmed).status, HttpStatus::Conflict);
    port.answer = std::unexpected{api::PortFailure::Unavailable};
    EXPECT_EQ(post(kConfirmed).status, HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD FBB0-7488-F8E6-2811
TEST_F(FsFormatEndpointTest, ADeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(kConfirmed));
    EXPECT_FALSE(port.source.has_value());
}

// uses-cert: stamp GOLD 9D02-D254-E61C-BF18
TEST_F(FsFormatEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);
    EXPECT_FALSE(port.source.has_value());
}

}  // namespace
