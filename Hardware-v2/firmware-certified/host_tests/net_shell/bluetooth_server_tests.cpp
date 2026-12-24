// uses-cert: stamp-file GOLD 6475-46E9-7B34-8F48
/// @file
/// The Bluetooth rows of the ApiServer over the fake HTTP seam.
#include <gtest/gtest.h>

#include <string>

#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell_test_constants.hpp"
#include "real_endpoints.hpp"

namespace {

using boot::HttpMethod;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using net_shell_test::LongSide;
using net_shell_test::RealEndpoints;

/// The server over every real endpoint and its fake port.
// uses-cert: stamp GOLD 360D-D1A1-BCA5-9471
class BluetoothServerTest : public ::testing::Test {
protected:
    FakeEspHttpApi http_;
    RealEndpoints endpoints_;
    LongSide long_;
    net_shell::ApiServer server_{
        http_, endpoints_.all(),
        long_.parts(endpoints_.extended.wifi.scan, endpoints_.radioLong(),
                    endpoints_.audio.bluetooth.longs.all())};
};

}  // namespace

// uses-cert: stamp GOLD 787F-E1C7-367E-2B88
TEST_F(BluetoothServerTest, TheBluetoothQueriesAreServedUnderTheLegacyPaths)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const char* path :
         {"/api/bluetooth/status", "/api/bluetooth/paired",
          "/api/bluetooth/a2dp-codec", "/api/bluetooth/speaker"}) {
        FakeHttpExchange exchange{std::string()};
        static_cast<void>(
            http_.deliver(HttpMethod::Get, path, exchange));
        EXPECT_EQ(exchange.state.replyStatus, boot::kHttpStatusOk) << path;
    }
    EXPECT_EQ(endpoints_.audio.bluetooth.fakes.state.reads,
              net_shell_test::kBtStateQueries);
    EXPECT_EQ(endpoints_.audio.bluetooth.fakes.store.reads, 1U);
}

// uses-cert: stamp GOLD DFC2-FC73-36DD-566C
TEST_F(BluetoothServerTest, TheBluetoothChangesAreServedUnderTheLegacyPaths)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const net_shell_test::Sent& sent : net_shell_test::kBtChanges) {
        FakeHttpExchange exchange{std::string(sent.body)};
        static_cast<void>(
            http_.deliver(sent.method, sent.path, exchange));
        EXPECT_EQ(exchange.state.replyStatus, boot::kHttpStatusOk)
            << sent.path;
    }
    EXPECT_EQ(endpoints_.audio.bluetooth.fakes.control.writes,
              net_shell_test::kBtControlChanges);
    EXPECT_EQ(endpoints_.audio.bluetooth.fakes.store.writes, 2U);
}

// uses-cert: stamp GOLD F464-FEC8-E495-83B3
TEST_F(BluetoothServerTest, TheLongOperationsRunOnTheWorker)
{
    ASSERT_TRUE(server_.start().has_value());

    for (const net_shell_test::Sent& sent :
         net_shell_test::kBtLongOperations) {
        FakeHttpExchange exchange{std::string(sent.body)};
        static_cast<void>(
            http_.deliver(sent.method, sent.path, exchange));
    }

    EXPECT_EQ(long_.worker.works, net_shell_test::kBtLongOperations.size());
    ASSERT_EQ(long_.deferring.held.size(),
              net_shell_test::kBtLongOperations.size());
    for (const auto& held : long_.deferring.held) {
        ASSERT_TRUE(held.answer.has_value());
        EXPECT_EQ(held.answer->status, boot::HttpStatus::Ok);
    }
}
