// uses-cert: stamp-file GOLD 693D-08D9-87A3-A717
/// @file
/// POST /api/listen/stop and POST /api/analog/off: the stop of a person.

#include <gtest/gtest.h>

#include <expected>

#include "api/analog_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_listen_stop.hpp"

namespace {

using api::ListenStopped;
using boot::HttpMethod;
using boot::HttpStatus;
using platform::PlatformError;

/// The stopper, the clock and the gate behind the endpoint.
// uses-cert: stamp GOLD 97AE-6680-09E7-156E
class ListenStopTest : public ::testing::Test {
protected:
    /// The answer to one POST.
    // uses-cert: stamp GOLD C6DE-0525-F30B-0596
    boot::HttpResponse post()
    {
        return endpoint.handle(api_test::requestOf(HttpMethod::Post, ""));
    }

    api_test::FakeListenStop stopper;
    api_test::FakeClock clock;
    api_test::FakeCommandGate gate;
    api::ListenStopEndpoint endpoint{
        api::ListenStopPorts{stopper, clock, gate}};
};

}  // namespace

// uses-cert: stamp GOLD C476-861B-4824-C19C
TEST_F(ListenStopTest, AStopThatMutesFirstAnswersStopping)
{
    clock.uptimeMs = api_test::kCommandAtMs;

    const auto response = post();

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"stopping"})");
    ASSERT_EQ(stopper.calls.size(), 1U);
    EXPECT_EQ(stopper.calls.back().channel, commands::Channel::Http);
    EXPECT_EQ(stopper.calls.back().at.fromOrigin().value(),
              api_test::kCommandAtMs);
    EXPECT_EQ(gate.asked, commands::CommandId::AnalogOff);
}

// uses-cert: stamp GOLD 4C35-ABA6-E492-2B3E
TEST_F(ListenStopTest, ADomainAlreadyOffAnswersOff)
{
    stopper.answer = ListenStopped::AlreadyOff;

    const auto response = post();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"off"})");
}

// uses-cert: stamp GOLD 3A0C-EE11-292D-343C
TEST_F(ListenStopTest, AFailureAnswersAsTheAnalogRoutes)
{
    stopper.answer = std::unexpected(PlatformError::OtaInProgress);

    const auto response = post();

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"ota_in_progress"})");
}

// uses-cert: stamp GOLD D308-CD8E-9E8B-BFEB
TEST_F(ListenStopTest, ARefusedCommandReachesNoStopper)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post());
    EXPECT_TRUE(stopper.calls.empty());
}

// uses-cert: stamp GOLD FAE3-A5B9-4055-2237
TEST_F(ListenStopTest, GetAndPutAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);
    api_test::expectNotServed(endpoint, HttpMethod::Put);
    EXPECT_TRUE(stopper.calls.empty());
}
