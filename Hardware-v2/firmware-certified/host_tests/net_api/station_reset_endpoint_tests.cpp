// uses-cert: stamp-file GOLD 0553-4232-6C91-267B
/// @file
/// The reset of an unreadable station list over a fake port.

#include <array>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "api/station_reset_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_station_reset.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr std::string_view kConfirmed = R"({"confirm":"erase-stations"})";

/// The fakes and the endpoint over them.
// uses-cert: stamp GOLD BDB1-BA70-2FD6-6C19
class StationResetEndpointTest : public ::testing::Test {
protected:
    api_test::FakeStationReset port;
    api_test::FakeCommandGate gate;
    api::StationsResetEndpoint endpoint{port, gate};

    /// The answer to a POST.
    // uses-cert: stamp GOLD 1DD4-D57E-1840-76FF
    boot::HttpResponse post(std::string_view body)
    {
        const std::string text(body);
        return endpoint.handle(requestOf(HttpMethod::Post, text));
    }

    /// A 400 with a reason, with the port left alone.
    // uses-cert: stamp GOLD 7EAF-500E-BB40-BBCB
    void expectBadRequest(std::string_view body, std::string_view reason)
    {
        const auto response = post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body, R"({"status":"error","reason":")" +
                                     std::string(reason) + R"("})")
            << body;
        EXPECT_EQ(port.resets, 0U) << body;
    }
};

// uses-cert: stamp GOLD 9BA8-FEAA-161E-657E
TEST_F(StationResetEndpointTest, TheConfirmedRequestResetsTheList)
{
    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"reset"})");
    EXPECT_EQ(gate.asked, commands::CommandId::StationsWrite);
    EXPECT_EQ(port.resets, 1U);
}

// uses-cert: stamp GOLD C1D1-FE7B-69CE-8DE7
TEST_F(StationResetEndpointTest, AMissingOrWrongWordIsNotConfirmed)
{
    for (const std::string_view body :
         {"{}", R"({"confirm":""})", R"({"confirm":"erase"})",
          R"({"confirm":"ERASE-STATIONS"})", R"({"confirm":true})",
          R"({"Confirm":"erase-stations"})"}) {
        expectBadRequest(body, "not_confirmed");
    }
}

// uses-cert: stamp GOLD A4E2-B9D2-0485-25B2
TEST_F(StationResetEndpointTest, AnUnreadableBodyIsInvalidJson)
{
    for (const std::string_view body : {"", "erase-stations", "[]", "{"}) {
        expectBadRequest(body, "invalid_json");
    }
}

// uses-cert: stamp GOLD 9D84-1C44-C4BE-3427
TEST_F(StationResetEndpointTest, AListThatIsNotUnreadableIsAConflict)
{
    port.failure = svc::StationListError::NotUnreadable;

    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"not_unreadable"})");
}

// uses-cert: stamp GOLD 37FD-7210-A0F4-D574
TEST_F(StationResetEndpointTest, AFailedWriteIsReported)
{
    port.failure = svc::StationListError::PersistFailed;

    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"persist_failed"})");
}

// uses-cert: stamp GOLD 7EF6-1263-F735-01BD
TEST_F(StationResetEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);
    api_test::expectNotServed(endpoint, HttpMethod::Put);

    EXPECT_EQ(port.resets, 0U);
}

// uses-cert: stamp GOLD BA38-6465-9384-0332
TEST_F(StationResetEndpointTest, ADeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(kConfirmed));
    EXPECT_EQ(port.resets, 0U);
}

}  // namespace
