// uses-cert: stamp-file GOLD 2B9E-DDE0-23C5-B7FA
/// @file
/// Tests of HttpServer on the fake HTTP seam: the routes, the listening
/// state, and the served-request rule behind isResponding().
#include <gtest/gtest.h>

#include <string>

#include "boot/boot_error.hpp"
#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot/ota_endpoint.hpp"
#include "../boot_core/fake_update_power.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "fake_boot_parts.hpp"
#include "board_rigs.hpp"
#include "concurrent_reader.hpp"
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
// uses-cert: stamp GOLD F11C-3B6F-59D8-C83B
class HttpServerFixture : public boot_shell_test::OtaFixture {
protected:
    /// Starts the server and expects success.
    // uses-cert: stamp GOLD 3372-8090-ED3A-CAD5
    void startServer()
    {
        ASSERT_TRUE(server_.start().has_value());
    }

    FakeEspHttpApi http_;
    boot_shell_test::RouteFakes routes_;
    FakeBootControl control_;
    boot_shell::IdfOtaSink sink_{ota_, table_};
    fakes::FakeUpdatePower power_;
    boot::OtaEndpoint upload_{table_, sink_, control_, power_};
    boot_shell::HttpServer server_{
        http_, boot_shell::ServerEndpoints{
            routes_.health, routes_.recovery, upload_, routes_.maintenance,
            boot_shell_test::kMaintenancePath, routes_.consent}};
};

}  // namespace

// uses-cert: stamp GOLD 2847-CF25-67DF-A085
TEST_F(HttpServerFixture, StartRegistersEveryRoute)
{
    startServer();

    ASSERT_EQ(http_.state.routes.size(), boot_shell_test::kBootRouteCount);
    EXPECT_TRUE(http_.state.listening);
    EXPECT_EQ(http_.state.routes.size(), boot_shell::kBootRouteCount);
    EXPECT_EQ(http_.state.routes[0].path, boot::kHealthPath);
    EXPECT_EQ(http_.state.routes[0].method, HttpMethod::Get);
    EXPECT_EQ(http_.state.routes[1].path, boot::kOtaPath);
    EXPECT_EQ(http_.state.routes[1].method, HttpMethod::Post);
    EXPECT_EQ(http_.state.routes[2].path, boot::kRecoveryPath);
    EXPECT_EQ(http_.state.routes[2].method, HttpMethod::Post);
    const auto& extra =
        http_.state.routes[boot_shell_test::kMaintenanceRouteIndex];
    EXPECT_EQ(extra.path, boot_shell_test::kMaintenancePath);
    EXPECT_EQ(extra.method, HttpMethod::Post);
    const auto& consent =
        http_.state.routes[boot_shell_test::kConsentRouteIndex];
    EXPECT_EQ(consent.path, boot::kConfirmConsentPath);
    EXPECT_EQ(consent.method, HttpMethod::Post);
}

/// The maintenance route answers with the status of its endpoint.
// uses-cert: stamp GOLD FA4D-14A4-05DD-3EFA
TEST_F(HttpServerFixture, MaintenanceRouteAnswersWithTheEndpointStatus)
{
    startServer();
    routes_.maintenance.status = boot::HttpStatus::Conflict;
    routes_.maintenance.body = "{\"error\":\"already_set\"}";
    FakeHttpExchange exchange{std::string()};

    const auto status = http_.deliver(
        HttpMethod::Post, boot_shell_test::kMaintenancePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusConflict);
    EXPECT_EQ(exchange.state.replyBody, routes_.maintenance.body);
}

/// The request body reaches the maintenance endpoint whole, because the
/// password travels in it.
// uses-cert: stamp GOLD 660E-BF9D-7977-A9C0
TEST_F(HttpServerFixture, MaintenanceRouteDeliversTheRequestBody)
{
    startServer();
    FakeHttpExchange exchange{boot_shell_test::kMaintenanceBody};

    const auto status = http_.deliver(
        HttpMethod::Post, boot_shell_test::kMaintenancePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(routes_.maintenance.log->lastBody,
              boot_shell_test::kMaintenanceBody);
}

/// A body longer than the limit is refused and never reaches the endpoint.
// uses-cert: stamp GOLD 7B70-392F-8E67-94E7
TEST_F(HttpServerFixture, MaintenanceRouteRefusesAnOversizedBody)
{
    startServer();
    FakeHttpExchange exchange{
        std::string(boot_shell::kMaxRequestBodyBytes.value() + 1, 'x')};

    const auto status = http_.deliver(
        HttpMethod::Post, boot_shell_test::kMaintenancePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusPayloadTooLarge);
    EXPECT_EQ(routes_.maintenance.log->count, 0);
}

/// A body that can not be read is refused and never reaches the endpoint.
// uses-cert: stamp GOLD C580-F773-AB34-6400
TEST_F(HttpServerFixture, MaintenanceRouteRefusesAnUnreadableBody)
{
    startServer();
    FakeHttpExchange exchange{boot_shell_test::kMaintenanceBody};
    exchange.state.readFault = boot_shell_test::kEspErrInvalidState;

    const auto status = http_.deliver(
        HttpMethod::Post, boot_shell_test::kMaintenancePath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusBadRequest);
    EXPECT_EQ(routes_.maintenance.log->count, 0);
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

// uses-cert: stamp GOLD 29D7-C405-1E91-023F
TEST_F(HttpServerFixture, RecoveryRouteAnswersWithTheEndpointStatus)
{
    startServer();
    routes_.recovery.status = boot::HttpStatus::Conflict;
    routes_.recovery.body = "{\"error\":\"no_safe_image\"}";
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Post, boot::kRecoveryPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusConflict);
    EXPECT_EQ(exchange.state.replyBody, routes_.recovery.body);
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

/// The Bluetooth routes: the state on GET, the pairing on POST.
// uses-cert: stamp GOLD 1D18-BCAF-C66F-1443
TEST_F(HttpServerFixture, RegistersTheBluetoothRoutes)
{
    startServer();

    ASSERT_EQ(http_.state.routes.size(), boot_shell_test::kBootRouteCount);
    const auto& status =
        http_.state.routes[boot_shell_test::kBtStatusRouteIndex];
    EXPECT_EQ(status.path, boot::kBtStatusPath);
    EXPECT_EQ(status.method, HttpMethod::Get);
    const auto& pair = http_.state.routes[boot_shell_test::kBtPairRouteIndex];
    EXPECT_EQ(pair.path, boot::kBtPairPath);
    EXPECT_EQ(pair.method, HttpMethod::Post);
}

/// Without the Bluetooth composed, its routes answer that nothing serves them.
// uses-cert: stamp GOLD 4C85-DE38-7AFD-58C5
TEST_F(HttpServerFixture, BluetoothRoutesNotComposedAreNotServed)
{
    startServer();
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Post, boot::kBtPairPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusNotFound);
}

/// Composed, the routes answer with their endpoints and count as served.
// uses-cert: stamp GOLD 152E-69CA-5003-A289
TEST_F(HttpServerFixture, BluetoothRoutesAnswerWithTheirEndpoints)
{
    boot_shell::HttpServer server{
        http_, boot_shell::ServerEndpoints{
            routes_.health, routes_.recovery, upload_, routes_.maintenance,
            boot_shell_test::kMaintenancePath, routes_.consent,
            {&routes_.health, &routes_.maintenance}}};
    ASSERT_TRUE(server.start().has_value());
    routes_.maintenance.status = boot::HttpStatus::Accepted;
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Post, boot::kBtPairPath, exchange);

    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(*status, boot::kHttpStatusAccepted);
    EXPECT_TRUE(server.isResponding());
}

/// The health source asks from another task while the server task starts
/// listening and answers: ThreadSanitizer must find no race.
// uses-cert: stamp GOLD F59E-B626-3909-C66A
TEST_F(HttpServerFixture, RespondingIsReadWhileARequestIsServed)
{
    auto reader = boot_shell_test::readUntilTrue(
        [this] { return server_.isResponding(); });
    startServer();
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Get, boot::kHealthPath, exchange);
    reader.request_stop();
    reader.join();

    ASSERT_TRUE(status.has_value());
    EXPECT_TRUE(server_.isResponding());
}

/// The same for the upload route, which has its own flag.
// uses-cert: stamp GOLD D3A1-C20D-732B-8930
TEST_F(HttpServerFixture, RespondingIsReadWhileAnUploadIsAnswered)
{
    startServer();
    auto reader = boot_shell_test::readUntilTrue(
        [this] { return server_.isResponding(); });
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Post, boot::kOtaPath, exchange);
    reader.request_stop();
    reader.join();

    ASSERT_TRUE(status.has_value());
    EXPECT_TRUE(server_.isResponding());
}
