// uses-cert: stamp-file GOLD 9B26-4D25-9108-C2EF
/// @file
/// The page row of the ApiServer over the fake HTTP seam.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "api/route_table.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell_test_constants.hpp"
#include "real_endpoints.hpp"

namespace {

using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using net_shell_test::LongSide;
using net_shell_test::RealEndpoints;

/// The server over every real endpoint and its fake port.
// uses-cert: stamp GOLD 6E6B-2971-BAA9-CDB9
class PageServerTest : public ::testing::Test {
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

// uses-cert: stamp GOLD 4F34-7E12-786F-98E5
TEST_F(PageServerTest, TheRootPageIsServedAsGzipEvenWhenTheGateDenies)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    FakeHttpExchange exchange{std::string()};
    static_cast<void>(
        http_.deliver(boot::HttpMethod::Get, api::kPagePath, exchange));

    const std::vector<std::string> expected{
        "type:text/html", "header:Content-Encoding=gzip",
        "chunk:" + std::string(net_shell_test::kFakePage), "end"};
    EXPECT_EQ(exchange.stream.calls, expected);
    EXPECT_TRUE(server_.isServing());
}

// uses-cert: stamp GOLD 7155-D772-8DD2-0B71
TEST_F(PageServerTest, TheUpdatePageIsServedAsGzipWithoutTheGate)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    FakeHttpExchange exchange{std::string()};
    static_cast<void>(
        http_.deliver(boot::HttpMethod::Get, "/update", exchange));

    const std::vector<std::string> expected{
        "type:text/html", "header:Content-Encoding=gzip",
        "chunk:" + std::string(net_shell_test::kFakeUpdatePage), "end"};
    EXPECT_EQ(exchange.stream.calls, expected);
    EXPECT_TRUE(server_.isServing());
}
