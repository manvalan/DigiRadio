// uses-cert: stamp-file GOLD D753-997B-2206-D20D
/// @file
/// GET /: a small fake page, sent with its type and its encoding.

#include <gtest/gtest.h>

#include <span>
#include <string>
#include <vector>

#include "api/route_table.hpp"
#include "boot/http_constants.hpp"
#include "fake_esp_http_api.hpp"
#include "net_shell/static_page_route.hpp"
#include "net_shell/stream_constants.hpp"

namespace {

using boot_shell_test::FakeHttpExchange;
using namespace std::string_literals;

constexpr std::size_t kBlock = net_shell::kPageChunkBytes.value();

/// A page of one whole block and a tail, with bytes that are not text.
// uses-cert: stamp GOLD B4BE-E136-CA1F-177A
std::string fakePage()
{
    std::string bytes(kBlock, 'a');
    bytes += "\x1f\x8b\0z"s;
    return bytes;
}

/// The route over the fake page.
// uses-cert: stamp GOLD B57E-BF69-7682-CEE4
struct Rig {
    std::string page = fakePage();
    net_shell::FixedPage source{std::as_bytes(std::span{page})};
    net_shell::StaticPageRoute route{source};
    FakeHttpExchange exchange{std::string()};

    // uses-cert: stamp GOLD BB9D-4040-BBA1-51C1
    const std::vector<std::string>& calls()
    {
        route.onRequest(exchange);
        return exchange.stream.calls;
    }
};

}  // namespace

// uses-cert: stamp GOLD 9D34-6724-49B5-1146
TEST(StaticPageRoute, ThePageIsSentAsGzipHtmlByteForByte)
{
    Rig rig;

    const std::vector<std::string> expected{
        "type:text/html", "header:Content-Encoding=gzip",
        "chunk:" + rig.page.substr(0, kBlock),
        "chunk:" + rig.page.substr(kBlock), "end"};

    EXPECT_EQ(rig.calls(), expected);
    EXPECT_TRUE(rig.route.served());
}

// uses-cert: stamp GOLD BF48-A2DE-ADBD-62E9
TEST(StaticPageRoute, ABlockThatCannotBeSentEndsNothing)
{
    Rig rig;
    rig.exchange.stream.failingChunk = 1;

    const auto calls = rig.calls();

    ASSERT_FALSE(calls.empty());
    EXPECT_EQ(calls.back(), "chunk:" + rig.page.substr(0, kBlock));
    EXPECT_FALSE(rig.route.served());
}

// uses-cert: stamp GOLD 8A96-9CDB-6319-474D
TEST(StaticPageRoute, ABodyOverTheLimitOfTheRowIsRefused)
{
    const net_shell::FixedPage source{{}};
    net_shell::StaticPageRoute route{source};
    FakeHttpExchange exchange{
        std::string(api::kPageRoutes.front().maxBody.value() + 1, ' ')};

    route.onRequest(exchange);

    EXPECT_EQ(exchange.state.replyStatus,
              boot::kHttpStatusPayloadTooLarge);
    EXPECT_EQ(exchange.state.replyBody, R"({"error":"body_too_large"})");
}
