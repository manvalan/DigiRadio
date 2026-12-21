// uses-cert: stamp-file GOLD BF1D-5332-1EB0-67E2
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
// uses-cert: stamp GOLD 977C-AF34-6B9F-DFF4
class StationResetEndpointTest : public ::testing::Test {
protected:
    api_test::FakeStationReset port;
    api_test::FakeCommandGate gate;
    api::StationsResetEndpoint endpoint{port, gate};

    /// The answer to a POST.
    // uses-cert: stamp GOLD 358D-70B3-0A8B-AD25
    boot::HttpResponse post(std::string_view body)
    {
        const std::string text(body);
        return endpoint.handle(requestOf(HttpMethod::Post, text));
    }

    /// A 400 with a reason, with the port left alone.
    // uses-cert: stamp GOLD 6919-BC2A-8670-C85D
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

// uses-cert: stamp GOLD 548B-702B-5D2B-DFA6
TEST_F(StationResetEndpointTest, TheConfirmedRequestResetsTheList)
{
    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"reset"})");
    EXPECT_EQ(gate.asked, commands::CommandId::StationsWrite);
    EXPECT_EQ(port.resets, 1U);
}

// uses-cert: stamp GOLD 180D-5D72-6D5E-9D52
TEST_F(StationResetEndpointTest, AMissingOrWrongWordIsNotConfirmed)
{
    for (const std::string_view body :
         {"{}", R"({"confirm":""})", R"({"confirm":"erase"})",
          R"({"confirm":"ERASE-STATIONS"})", R"({"confirm":true})",
          R"({"Confirm":"erase-stations"})"}) {
        expectBadRequest(body, "not_confirmed");
    }
}

// uses-cert: stamp GOLD 3FF6-E004-54C9-A734
TEST_F(StationResetEndpointTest, AnUnreadableBodyIsInvalidJson)
{
    for (const std::string_view body : {"", "erase-stations", "[]", "{"}) {
        expectBadRequest(body, "invalid_json");
    }
}

// uses-cert: stamp GOLD A4F4-F18C-1954-2752
TEST_F(StationResetEndpointTest, AListThatIsNotUnreadableIsAConflict)
{
    port.failure = svc::StationListError::NotUnreadable;

    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"not_unreadable"})");
}

// uses-cert: stamp GOLD F51F-F0B0-82CE-D6C2
TEST_F(StationResetEndpointTest, AFailedWriteIsReported)
{
    port.failure = svc::StationListError::PersistFailed;

    const auto response = post(kConfirmed);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"persist_failed"})");
}

// uses-cert: stamp GOLD 3EAF-B2B1-9B9E-2174
TEST_F(StationResetEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);
    api_test::expectNotServed(endpoint, HttpMethod::Put);

    EXPECT_EQ(port.resets, 0U);
}

// uses-cert: stamp GOLD EA81-B2E5-20C3-E559
TEST_F(StationResetEndpointTest, ADeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(kConfirmed));
    EXPECT_EQ(port.resets, 0U);
}

}  // namespace
