// uses-cert: stamp-file GOLD 26B7-99A1-ED57-414A
/// @file
/// Tests of HttpServer on the fake HTTP seam: the three routes, the listening
/// state, and the served-request rule behind isResponding().
#include <gtest/gtest.h>

#include <string>

#include "boot/boot_error.hpp"
#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::BootError;
using boot::HttpMethod;
using boot_shell_test::FakeBootControl;
using boot_shell_test::FakeEndpoint;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;

/// Fixture: the server over the fake HTTP seam, with the OTA endpoint built
/// on the real slot table and sink over the fake OTA flash.
// uses-cert: stamp GOLD 5474-00D6-9939-1940
class HttpServerFixture : public boot_shell_test::OtaFixture {
protected:
    /// Starts the server and expects success.
    // uses-cert: stamp GOLD 3372-8090-ED3A-CAD5
    void startServer()
    {
        ASSERT_TRUE(server_.start().has_value());
    }

    FakeEspHttpApi http_;
    FakeEndpoint health_;
    FakeEndpoint recovery_;
    FakeBootControl control_;
    boot_shell::IdfOtaSink sink_{ota_, table_};
    boot::OtaEndpoint upload_{table_, sink_, control_};
    boot_shell::HttpServer server_{
        http_, boot_shell::ServerEndpoints{health_, recovery_, upload_}};
};

}  // namespace

// uses-cert: stamp GOLD 1A33-C351-FFDE-4D24
TEST_F(HttpServerFixture, StartRegistersTheThreeBootRoutes)
{
    startServer();

    ASSERT_EQ(http_.state.routes.size(), boot_shell_test::kBootRouteCount);
    EXPECT_TRUE(http_.state.listening);
    EXPECT_EQ(http_.state.routes[0].path, boot::kHealthPath);
    EXPECT_EQ(http_.state.routes[0].method, HttpMethod::Get);
    EXPECT_EQ(http_.state.routes[1].path, boot::kOtaPath);
    EXPECT_EQ(http_.state.routes[1].method, HttpMethod::Post);
    EXPECT_EQ(http_.state.routes[2].path, boot::kRecoveryPath);
    EXPECT_EQ(http_.state.routes[2].method, HttpMethod::Post);
}

// uses-cert: stamp GOLD 485D-B2B5-92BB-5E4E
TEST_F(HttpServerFixture, FailedListenIsListenFailed)
{
    http_.state.faults.start = boot_shell_test::kEspErrInvalidState;

    const auto result = server_.start();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ListenFailed);
    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD 886D-6EC9-1949-80CB
TEST_F(HttpServerFixture, FailedRouteRegistrationIsListenFailed)
{
    http_.state.faults.route = boot_shell_test::kEspErrInvalidArg;

    const auto result = server_.start();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ListenFailed);
}

// uses-cert: stamp GOLD 7906-8611-EB38-A9B9
TEST_F(HttpServerFixture, NotRespondingBeforeAnyRequestIsServed)
{
    startServer();

    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD 63EE-57D0-8E02-0EB6
TEST_F(HttpServerFixture, RespondingOnceAServedRequestIsAnswered)
{
    startServer();
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Get, boot::kHealthPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusOk);
    EXPECT_TRUE(server_.isResponding());
}

// uses-cert: stamp GOLD 828B-4648-5497-2FE5
TEST_F(HttpServerFixture, RecoveryRouteAnswersWithTheEndpointStatus)
{
    startServer();
    recovery_.status = boot::HttpStatus::Conflict;
    recovery_.body = "{\"error\":\"no_safe_image\"}";
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Post, boot::kRecoveryPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusConflict);
    EXPECT_EQ(exchange.state.replyBody, recovery_.body);
}

// uses-cert: stamp GOLD 7625-B44A-4BA3-F2B1
TEST_F(HttpServerFixture, MethodMismatchReachesNoRoute)
{
    startServer();
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Get, boot::kRecoveryPath, exchange);

    EXPECT_FALSE(status.has_value());
    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD 2252-3D31-57B9-D97A
TEST_F(HttpServerFixture, RequestWhoseAnswerFailsIsNotServed)
{
    startServer();
    FakeHttpExchange exchange{std::string()};
    exchange.state.replyFault = boot_shell_test::kEspErrFlashFailed;

    static_cast<void>(
        http_.deliver(HttpMethod::Get, boot::kHealthPath, exchange));

    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD 5289-8C3E-5E48-1ECA
TEST_F(HttpServerFixture, OtaRouteRefusesAnEmptyBodyWithoutWriting)
{
    startServer();
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Post, boot::kOtaPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusBadRequest);
    EXPECT_EQ(control_.selects, 0);
    EXPECT_EQ(control_.restarts, 0);
}
