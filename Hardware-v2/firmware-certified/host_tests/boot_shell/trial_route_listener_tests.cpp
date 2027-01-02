// uses-cert: stamp-file GOLD 0E45-8AC0-53E3-7B18
/// @file
/// Tests of the listener of the trial image on the fake HTTP seam: the
/// server first, then the trial route on GET and PUT, resumed after a
/// refusal.

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "boot/http_listener.hpp"
#include "boot_shell/trial_route_listener.hpp"
#include "fake_esp_http_api.hpp"

namespace {

using boot::BootError;
using boot::HttpMethod;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;

/// Path of the trial route in the tests.
constexpr char kPath[] = "/api/trial/test";

/// Server that counts its starts and fails on demand.
// uses-cert: stamp GOLD A3A1-BA2E-B9AF-5B3A
class FakeServer final : public boot::IHttpListener {
public:
    /// Starts so far.
    std::size_t starts = 0;
    /// Error of the next starts, when set.
    std::optional<BootError> failure;

    /// Counts the start, then fails when asked to.
    // uses-cert: stamp GOLD 8FBC-26CC-6B9F-7F0B
    std::expected<void, BootError> start() override
    {
        ++starts;
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

/// Endpoint that notes the method of every request.
// uses-cert: stamp GOLD 11DB-08D2-7966-3C1E
class MethodEndpoint final : public boot::IEndpoint {
public:
    /// Methods received, in order.
    std::vector<HttpMethod> methods;

    /// Notes the method and answers 200.
    // uses-cert: stamp GOLD 6635-9907-4E61-B971
    boot::HttpResponse handle(const boot::HttpRequest& request) override
    {
        methods.push_back(request.method);
        return boot::HttpResponse{boot::HttpStatus::Ok, "{}"};
    }
};

}  // namespace

/// Fixture: the listener over a fake server, the fake seam and an endpoint.
// uses-cert: stamp GOLD 2036-945F-ED4D-E1DC
class TrialListenerFixture : public ::testing::Test {
protected:
    /// Delivers a request of the method to the trial path.
    // uses-cert: stamp GOLD 0E88-5C5C-AF93-3E4E
    bool deliver(HttpMethod method)
    {
        FakeHttpExchange exchange{""};
        return http_.deliver(method, kPath, exchange).has_value();
    }

    FakeServer server_;
    FakeEspHttpApi http_;
    MethodEndpoint endpoint_;
    boot_shell::TrialRouteListener listener_{
        boot_shell::TrialRouteParts{server_, http_, endpoint_, kPath}};
};

// uses-cert: stamp GOLD 173C-3895-574A-392A
TEST_F(TrialListenerFixture, StartServesTheRouteOnGetAndPut)
{
    ASSERT_TRUE(listener_.start().has_value());

    EXPECT_EQ(server_.starts, 1U);
    ASSERT_EQ(http_.state.routes.size(), 2U);
    EXPECT_TRUE(deliver(HttpMethod::Get));
    EXPECT_TRUE(deliver(HttpMethod::Put));
    EXPECT_FALSE(deliver(HttpMethod::Post));
    EXPECT_EQ(endpoint_.methods,
              (std::vector<HttpMethod>{HttpMethod::Get, HttpMethod::Put}));
}

// uses-cert: stamp GOLD 67FF-4DAA-C9D9-4F94
TEST_F(TrialListenerFixture, AServerThatFailsGetsNoTrialRoute)
{
    server_.failure = BootError::ListenFailed;

    const auto started = listener_.start();

    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), BootError::ListenFailed);
    EXPECT_TRUE(http_.state.routes.empty());
}

// uses-cert: stamp GOLD A7FF-ED38-DD8B-C721
TEST_F(TrialListenerFixture, ARefusedRouteFailsAndIsAskedAgainAlone)
{
    http_.state.faults.routeSlots = 1;

    const auto first = listener_.start();

    ASSERT_FALSE(first.has_value());
    EXPECT_EQ(first.error(), BootError::ListenFailed);
    ASSERT_EQ(http_.state.routes.size(), 1U);
    http_.state.faults.routeSlots.reset();
    ASSERT_TRUE(listener_.start().has_value());
    EXPECT_EQ(http_.state.routes.size(), 2U);
    EXPECT_EQ(server_.starts, 2U);
}

// uses-cert: stamp GOLD 7917-AC7C-6679-1D3F
TEST_F(TrialListenerFixture, AnotherStartRegistersNothingMore)
{
    ASSERT_TRUE(listener_.start().has_value());
    ASSERT_TRUE(listener_.start().has_value());

    EXPECT_EQ(http_.state.routes.size(), 2U);
}
