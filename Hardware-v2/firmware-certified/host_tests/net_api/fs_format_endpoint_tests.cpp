// uses-cert: stamp-file GOLD D048-F811-7831-6290
/// @file
/// POST /api/fs/format over a fake port.

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>

#include <gtest/gtest.h>

#include "api/fs_format_endpoint.hpp"
#include "endpoint_test_support.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr std::string_view kConfirmed = R"({"confirm":"erase-filesystem"})";

/// Port that records the command it got.
// uses-cert: stamp GOLD B6B0-C261-BC02-03B4
class FakeFsControl final : public api::IFsControl {
public:
    // uses-cert: stamp GOLD 95DB-3C77-1B85-F533
    [[nodiscard]] std::expected<void, api::FsFormatRefusal> requestFormat(
        const platform::ExplicitCommand& command) override
    {
        source.emplace(command.source());
        return answer;
    }

    std::optional<platform::CommandSource> source;
    std::expected<void, api::FsFormatRefusal> answer{};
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

/// One refusal of the port and the answer it must get.
using RefusalRow =
    std::tuple<api::FsFormatRefusal, HttpStatus, std::string_view>;

/// Every refusal, in the order of FsFormatRefusal.
const std::array<RefusalRow, api::kFsFormatRefusals> kRefusalRows{{
    {api::FsFormatRefusal::NotAPerson, HttpStatus::Forbidden, "forbidden"},
    {api::FsFormatRefusal::Unavailable, HttpStatus::ServiceUnavailable,
     "unavailable"},
    {api::FsFormatRefusal::VolumeMounted, HttpStatus::Conflict,
     "volume_mounted"},
    {api::FsFormatRefusal::AlreadyRunning, HttpStatus::Conflict,
     "already_running"},
    {api::FsFormatRefusal::OtaInProgress, HttpStatus::Conflict,
     "ota_in_progress"},
    {api::FsFormatRefusal::BatteryLow, HttpStatus::Conflict,
     "battery_low"}}};

/// Each refusal of the port has its own status and reason, one row each.
// uses-cert: stamp GOLD BC2C-A7DA-BE51-77D8
TEST_F(FsFormatEndpointTest, EachRefusalHasItsStatusAndReason)
{
    for (const auto& [why, status, reason] : kRefusalRows) {
        port.answer = std::unexpected{why};
        const auto response = post(kConfirmed);
        EXPECT_EQ(response.status, status) << reason;
        EXPECT_EQ(response.body, R"({"status":"error","reason":")" +
                                     std::string{reason} + R"("})");
    }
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
