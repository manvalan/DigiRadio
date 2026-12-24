// uses-cert: stamp-file GOLD FDBB-E0B0-0C95-B336
/// @file
/// The long route over the long worker: refusals, busy worker, closed
/// client, deadline and the release of every held request.
#include <gtest/gtest.h>

#include <string>
#include <thread>

#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/status_answers.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_long_parts.hpp"
#include "fake_timing_apis.hpp"
#include "net_shell/long_route.hpp"
#include "net_shell/long_task_constants.hpp"
#include "net_shell/long_worker_task.hpp"
#include "net_shell_test_constants.hpp"

namespace {

using boot::HttpStatus;
using boot_shell_test::FakeHttpExchange;

/// The route and the worker over their fakes; no task runs by itself.
// uses-cert: stamp GOLD 0BEA-83F2-6517-AE69
class LongRouteRig : public ::testing::Test {
protected:
    boot_shell_test::FakeEspTaskApi tasks;
    net_shell_test::FakeWorkSignal signal;
    net_shell_test::StoppableRun run;
    net_shell::LongWorkerTask worker{tasks, signal, run};
    net_shell_test::FakeDeferringApi deferring;
    net_shell_test::FakeLongEndpoint endpoint;
    net_shell::LongRoute route{endpoint, worker, deferring,
                               net_shell_test::kLongRow};

    /// Delivers a request with the body and returns the exchange.
    // uses-cert: stamp GOLD E282-BEC0-0B5B-06CC
    FakeHttpExchange send(std::string body = "{}")
    {
        FakeHttpExchange exchange{std::move(body)};
        route.onRequest(exchange);
        return exchange;
    }
};

/// The same rig with the worker running on a thread of its own.
// uses-cert: stamp GOLD 216C-CB55-2CD9-FAD4
class RunningLongRoute : public LongRouteRig {
protected:
    // uses-cert: stamp GOLD D788-DCE8-C4C5-8A85
    ~RunningLongRoute() override
    {
        run.stop();
        signal.raise();
        thread_.join();
    }

private:
    std::thread thread_{[this] { worker.run(); }};
};

// uses-cert: stamp GOLD 6568-0A67-1008-D21D
TEST_F(LongRouteRig, TheTaskHasItsOwnStack)
{
    ASSERT_TRUE(worker.start());

    ASSERT_TRUE(tasks.started());
    EXPECT_EQ(tasks.started()->stackWords, net_shell::kLongTaskStackBytes);
    EXPECT_STREQ(tasks.started()->name, net_shell::kLongTaskName);
}

// uses-cert: stamp GOLD 4CD6-419D-F88F-9D08
TEST_F(LongRouteRig, ATaskThatCanNotStartIsReported)
{
    tasks.failWith(boot_shell::kEspFail);

    const auto started = worker.start();

    ASSERT_FALSE(started);
    EXPECT_EQ(started.error(), boot::BootError::TaskStartFailed);
}

// uses-cert: stamp GOLD 14BA-51C6-BFA8-7F7A
TEST_F(LongRouteRig, ARefusalIsAnsweredAtOnceWithoutTheWorker)
{
    for (const HttpStatus status :
         {HttpStatus::Forbidden, HttpStatus::BadRequest}) {
        endpoint.refused = boot::HttpResponse{status, "{}"};

        const FakeHttpExchange exchange = send();

        EXPECT_EQ(exchange.state.replyStatus,
                  static_cast<std::uint16_t>(status));
    }
    EXPECT_TRUE(deferring.held.empty());
}

// uses-cert: stamp GOLD B8B8-8551-482D-E1C5
TEST_F(LongRouteRig, ABodyOverTheLimitOfTheRowIsRefusedAtOnce)
{
    const std::size_t limit = net_shell_test::kLongRow.maxBody.value();

    const FakeHttpExchange exchange = send(std::string(limit + 1, ' '));

    EXPECT_EQ(exchange.state.replyStatus,
              static_cast<std::uint16_t>(HttpStatus::PayloadTooLarge));
    EXPECT_TRUE(deferring.held.empty());
}

// uses-cert: stamp GOLD 3961-E4F4-1554-1C1E
TEST_F(LongRouteRig, ARequestThatCanNotBeHeldIsUnavailable)
{
    deferring.failing = true;

    const FakeHttpExchange exchange = send();

    EXPECT_EQ(exchange.state.replyStatus,
              static_cast<std::uint16_t>(HttpStatus::ServiceUnavailable));
}

// uses-cert: stamp GOLD 85EF-E0A5-B62F-3D8E
TEST_F(LongRouteRig, ASecondWorkIsBusyWhileTheFirstOneIsNotDone)
{
    const FakeHttpExchange first = send();
    const FakeHttpExchange second = send();

    ASSERT_EQ(deferring.held.size(), 2U);
    EXPECT_FALSE(deferring.held.front().answer);
    ASSERT_TRUE(deferring.held.back().answer);
    EXPECT_EQ(deferring.held.back().answer->status, HttpStatus::Conflict);
    EXPECT_EQ(deferring.held.back().answer->body,
              api::errorAnswer(api::tokens::kBusy));
    EXPECT_EQ(deferring.held.back().releases, 1);
    EXPECT_EQ(second.state.replyStatus, 0);
}

// uses-cert: stamp GOLD 4EBD-AF49-338E-C3F3
TEST_F(RunningLongRoute, TheWorkerAnswersAndReleases)
{
    const FakeHttpExchange exchange = send("{\"a\":1}");
    deferring.awaitRelease();

    EXPECT_EQ(exchange.state.replyStatus, 0);
    ASSERT_TRUE(deferring.held.front().answer);
    EXPECT_EQ(deferring.held.front().answer->status, HttpStatus::Ok);
    EXPECT_EQ(deferring.held.front().answer->body, "{\"a\":1}");
    EXPECT_EQ(deferring.held.front().releases, 1);
}

// uses-cert: stamp GOLD 346B-E5B4-7E81-5336
TEST_F(RunningLongRoute, AnOperationPastItsDeadlineAnswersTimeout)
{
    endpoint.port.needs = api::kWifiScanDeadline + core::Delay<core::ms>{1};

    send();
    deferring.awaitRelease();

    ASSERT_TRUE(deferring.held.front().answer);
    EXPECT_EQ(deferring.held.front().answer->body,
              api::errorAnswer(api::tokens::kTimeout));
    EXPECT_EQ(deferring.held.front().releases, 1);
}

// uses-cert: stamp GOLD 55E2-F4E8-5700-5F37
TEST_F(RunningLongRoute, AClosedClientIsReleasedAndTheWorkerIsFree)
{
    deferring.client = net_shell_test::Client::Gone;
    send();
    deferring.awaitRelease();
    deferring.client = net_shell_test::Client::Connected;

    send();
    deferring.awaitRelease();

    EXPECT_FALSE(deferring.held.front().answer);
    EXPECT_EQ(deferring.held.front().releases, 1);
    ASSERT_TRUE(deferring.held.back().answer);
    EXPECT_EQ(deferring.held.back().answer->status, HttpStatus::Ok);
}

// uses-cert: stamp GOLD 4C50-9E90-00F8-0C41
TEST_F(RunningLongRoute, EveryHeldRequestIsReleasedOnceUnderLoad)
{
    for (int round = 0; round < net_shell_test::kStormRequests; ++round) {
        send();
    }
    for (int round = 0; round < net_shell_test::kStormRequests; ++round) {
        deferring.awaitRelease();
    }

    for (const auto& held : deferring.held) {
        EXPECT_EQ(held.releases, 1);
        ASSERT_TRUE(held.answer);
    }
}

// uses-cert: stamp GOLD 9406-3B94-4675-C424
TEST_F(LongRouteRig, IsNotServingBeforeAnyRequest)
{
    EXPECT_FALSE(route.served());
}

// uses-cert: stamp GOLD 7FB5-C04B-66EE-F07D
TEST_F(LongRouteRig, ARefusalSentAtOnceCountsAsServed)
{
    endpoint.refused = boot::HttpResponse{HttpStatus::Forbidden, "{}"};

    send();

    EXPECT_TRUE(route.served());
}

// uses-cert: stamp GOLD A2BB-4217-8259-3AFA
TEST_F(LongRouteRig, ARequestHandedToTheWorkerCountsAsServed)
{
    send();

    EXPECT_TRUE(route.served());
}

}  // namespace
