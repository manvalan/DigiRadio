// uses-cert: stamp-file GOLD C884-C484-803D-1B6C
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
// uses-cert: stamp GOLD 233D-D8A2-27A1-8C42
class HttpServerFixture : public boot_shell_test::OtaFixture {
protected:
    /// Starts the server and expects success.
    // uses-cert: stamp GOLD 3AAF-6662-E897-27F7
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

// uses-cert: stamp GOLD F065-54B1-11F8-D3FA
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
// uses-cert: stamp GOLD 326D-1270-1AD7-C3C4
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
// uses-cert: stamp GOLD DE61-E42A-61BD-0680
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
// uses-cert: stamp GOLD 1780-D91D-E153-FA5F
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
// uses-cert: stamp GOLD 032C-684F-50A9-88AA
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

// uses-cert: stamp GOLD A58D-0BC5-B92F-69D6
TEST_F(HttpServerFixture, FailedListenIsListenFailed)
{
    http_.state.faults.start = boot_shell_test::kEspErrInvalidState;

    const auto result = server_.start();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ListenFailed);
    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD F011-E8C0-32A9-D7E9
TEST_F(HttpServerFixture, FailedRouteRegistrationIsListenFailed)
{
    http_.state.faults.route = boot_shell_test::kEspErrInvalidArg;

    const auto result = server_.start();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::ListenFailed);
}

/// The server keeps the routes it took: a retry goes on from the refused
/// one, here the second route of the Bluetooth.
// uses-cert: stamp GOLD A15B-332B-865A-0B26
TEST_F(HttpServerFixture, AFailedRegistrationResumesAtTheRefusedRow)
{
    http_.state.faults.routeSlots = boot_shell_test::kBtPairRouteIndex;
    ASSERT_FALSE(server_.start().has_value());
    http_.state.faults.routeSlots.reset();

    ASSERT_TRUE(server_.start().has_value());

    ASSERT_EQ(http_.state.routes.size(), boot_shell_test::kBootRouteCount);
    EXPECT_EQ(http_.state.routes.back().path, boot::kBtPairPath);
}

/// A server that listens is not started again, however often the routes fail.
// uses-cert: stamp GOLD 4B9B-9A6B-F181-58FC
TEST_F(HttpServerFixture, ARetryNeverStartsTheServerTwice)
{
    http_.state.faults.route = boot_shell_test::kEspErrInvalidArg;
    ASSERT_FALSE(server_.start().has_value());
    ASSERT_FALSE(server_.start().has_value());
    http_.state.faults.route = boot_shell::kEspOk;

    ASSERT_TRUE(server_.start().has_value());

    EXPECT_EQ(http_.state.starts, 1U);
}

/// A start after a whole one succeeds and asks the seam for nothing: there
/// is no stop, so the server still listens with all its routes.
// uses-cert: stamp GOLD 6F81-7102-D629-64EE
TEST_F(HttpServerFixture, AStartedServerIsNeverStartedAgain)
{
    ASSERT_TRUE(server_.start().has_value());
    const auto routes = http_.state.routes.size();

    ASSERT_TRUE(server_.start().has_value());

    EXPECT_EQ(http_.state.starts, 1U);
    EXPECT_EQ(http_.state.routes.size(), routes);
}

/// A server that never listened is started again.
// uses-cert: stamp GOLD CC86-9F22-72C2-1842
TEST_F(HttpServerFixture, AFailedListenIsTriedAgain)
{
    http_.state.faults.start = boot_shell_test::kEspErrInvalidState;
    ASSERT_FALSE(server_.start().has_value());
    http_.state.faults.start = boot_shell::kEspOk;

    ASSERT_TRUE(server_.start().has_value());

    EXPECT_EQ(http_.state.starts, 2U);
    EXPECT_EQ(http_.state.routes.size(), boot_shell_test::kBootRouteCount);
}

// uses-cert: stamp GOLD D038-0A9F-A0E8-4A2B
TEST_F(HttpServerFixture, NotRespondingBeforeAnyRequestIsServed)
{
    startServer();

    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD 3AC1-5D6F-4F8F-D253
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

// uses-cert: stamp GOLD ABC8-84B9-3608-D680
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

// uses-cert: stamp GOLD 0D7C-0757-A968-0698
TEST_F(HttpServerFixture, MethodMismatchReachesNoRoute)
{
    startServer();
    FakeHttpExchange exchange{std::string()};

    const auto status =
        http_.deliver(HttpMethod::Get, boot::kRecoveryPath, exchange);

    EXPECT_FALSE(status.has_value());
    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD D621-5ACD-4BD0-49D6
TEST_F(HttpServerFixture, RequestWhoseAnswerFailsIsNotServed)
{
    startServer();
    FakeHttpExchange exchange{std::string()};
    exchange.state.replyFault = boot_shell_test::kEspErrFlashFailed;

    static_cast<void>(
        http_.deliver(HttpMethod::Get, boot::kHealthPath, exchange));

    EXPECT_FALSE(server_.isResponding());
}

// uses-cert: stamp GOLD E940-AFA6-45B0-00DD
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
// uses-cert: stamp GOLD 8AFA-8162-A815-5B4D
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
// uses-cert: stamp GOLD 4F65-E51D-D8AA-D571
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
// uses-cert: stamp GOLD DA59-53CA-86D1-DA57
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
// uses-cert: stamp GOLD 04AC-2A57-7AFF-AEBB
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
// uses-cert: stamp GOLD 8459-58B7-57BD-F00B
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
