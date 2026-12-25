// uses-cert: stamp-file GOLD CB73-56EE-286E-548F
/// @file
/// The page row of the ApiServer over the fake HTTP seam.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "page_answer_calls.hpp"
#include "api/route_table.hpp"
#include "fake_access_point_state.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell/switched_page.hpp"
#include "net_shell_test_constants.hpp"
#include "real_endpoints.hpp"

namespace {

using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using net_shell::AccessPointState;
using net_shell_test::LongSide;
using net_shell_test::RealEndpoints;

/// The server over every real endpoint and its fake port.
// uses-cert: stamp GOLD 5590-78EB-3009-A9A7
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

/// The server as the composition builds it: GET / switches on the state of
/// the access point.
// uses-cert: stamp GOLD 393F-E085-3733-CB14
class SwitchedServerTest : public ::testing::Test {
protected:
    /// The body of the page served on the path.
    // uses-cert: stamp GOLD 882C-3570-91D3-4E6A
    std::string bodyOf(const char* path)
    {
        FakeHttpExchange exchange{std::string()};
        static_cast<void>(
            http_.deliver(boot::HttpMethod::Get, path, exchange));
        // The one chunk comes just before the end.
        const auto& calls = exchange.stream.calls;
        return calls.at(calls.size() - 2);
    }

    FakeEspHttpApi http_;
    RealEndpoints endpoints_;
    LongSide long_;
    net_shell_test::FakeAccessPointState ap_;
    net_shell::SwitchedPage root_{net_shell_test::fakePages().board,
                                  net_shell_test::fakePages().setup, ap_};
    net_shell::ApiServer server_{
        http_,
        endpoints_.all({root_, net_shell_test::fakePages().update,
                        net_shell_test::fakePages().setup}),
        long_.parts(endpoints_.extended.wifi.scan, endpoints_.radioLong(),
                    endpoints_.audio.bluetooth.longs.all())};
};

/// The one chunk of a fake page, as the fake exchange records it.
// uses-cert: stamp GOLD 1BC0-952C-0C19-868D
std::string chunkOf(std::string_view page)
{
    return "chunk:" + std::string(page);
}

}  // namespace

// uses-cert: stamp GOLD 5FE7-D62F-6CB2-6F68
TEST_F(PageServerTest, TheRootPageIsServedAsGzipEvenWhenTheGateDenies)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    FakeHttpExchange exchange{std::string()};
    static_cast<void>(
        http_.deliver(boot::HttpMethod::Get, api::kPagePath, exchange));

    EXPECT_EQ(exchange.stream.calls,
              net_shell_test::wholePageCalls(net_shell_test::kFakePage));
    EXPECT_TRUE(server_.isServing());
}

// uses-cert: stamp GOLD 8BDC-8563-7E3C-12B8
TEST_F(PageServerTest, TheUpdatePageIsServedAsGzipWithoutTheGate)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    FakeHttpExchange exchange{std::string()};
    static_cast<void>(
        http_.deliver(boot::HttpMethod::Get, "/update", exchange));

    EXPECT_EQ(exchange.stream.calls, net_shell_test::wholePageCalls(
                                         net_shell_test::kFakeUpdatePage));
    EXPECT_TRUE(server_.isServing());
}

// uses-cert: stamp GOLD 0B38-BE23-A541-1196
TEST_F(SwitchedServerTest, TheRootFollowsTheAccessPoint)
{
    ASSERT_TRUE(server_.start().has_value());

    EXPECT_EQ(bodyOf(api::kPagePath), chunkOf(net_shell_test::kFakePage));
    ap_.state = AccessPointState::On;
    EXPECT_EQ(bodyOf(api::kPagePath),
              chunkOf(net_shell_test::kFakeSetupPage));
    ap_.state = AccessPointState::Off;
    EXPECT_EQ(bodyOf(api::kPagePath), chunkOf(net_shell_test::kFakePage));
}

// uses-cert: stamp GOLD 0E78-AE6D-2D45-412E
TEST_F(SwitchedServerTest, TheSetupPathAlwaysServesTheSetupPage)
{
    ASSERT_TRUE(server_.start().has_value());
    endpoints_.ports.gate.answer = commands::Verdict::Denied;

    EXPECT_EQ(bodyOf("/setup"), chunkOf(net_shell_test::kFakeSetupPage));
    ap_.state = AccessPointState::On;
    EXPECT_EQ(bodyOf("/setup"), chunkOf(net_shell_test::kFakeSetupPage));
    EXPECT_TRUE(server_.isServing());
}
