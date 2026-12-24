// uses-cert: stamp-file GOLD 0266-A6F8-631E-0305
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
// uses-cert: stamp GOLD A353-BA43-E648-9FE1
class FakeFsControl final : public api::IFsControl {
public:
    // uses-cert: stamp GOLD 9CE2-5DF8-B997-A812
    [[nodiscard]] std::expected<void, api::PortFailure> requestFormat(
        const platform::ExplicitCommand& command) override
    {
        source.emplace(command.source());
        return answer;
    }

    std::optional<platform::CommandSource> source;
    std::expected<void, api::PortFailure> answer{};
};

// uses-cert: stamp GOLD C824-CA98-7B3E-DE0D
class FsFormatEndpointTest : public ::testing::Test {
protected:
    FakeFsControl port;
    api_test::FakeCommandGate gate;
    commands::CommandDispatcher dispatcher;
    api::FsFormatEndpoint endpoint{port, gate, dispatcher};

    // uses-cert: stamp GOLD FA30-E538-2998-BD17
    boot::HttpResponse post(std::string_view body)
    {
        return endpoint.handle(
            requestOf(HttpMethod::Post, std::string(body)));
    }
};

// uses-cert: stamp GOLD 771F-1E51-C002-7206
TEST_F(FsFormatEndpointTest, TheConfirmedRequestIsAcceptedAsHttp)
{
    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"accepted"})");
    EXPECT_EQ(gate.asked, commands::CommandId::FsFormat);
    EXPECT_EQ(port.source, platform::CommandSource::Http);
}

// uses-cert: stamp GOLD F647-4B59-E81B-CC1D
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

// uses-cert: stamp GOLD FB4E-E345-1EAA-CADB
TEST_F(FsFormatEndpointTest, ARefusalOfThePortIsAConflictOrUnavailable)
{
    port.answer = std::unexpected{api::PortFailure::Rejected};
    EXPECT_EQ(post(kConfirmed).status, HttpStatus::Conflict);
    port.answer = std::unexpected{api::PortFailure::Unavailable};
    EXPECT_EQ(post(kConfirmed).status, HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD 0EAD-E2AC-736C-9019
TEST_F(FsFormatEndpointTest, ALowBatteryIsAConflictWithItsName)
{
    port.answer = std::unexpected{api::PortFailure::BatteryLow};
    const auto response = post(kConfirmed);
    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"battery_low"})");
}

// uses-cert: stamp GOLD 76EB-E8AD-C682-7ADB
TEST_F(FsFormatEndpointTest, ADeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(kConfirmed));
    EXPECT_FALSE(port.source.has_value());
}

// uses-cert: stamp GOLD 7DAA-18EC-5D6F-8B63
TEST_F(FsFormatEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);
    EXPECT_FALSE(port.source.has_value());
}

}  // namespace
