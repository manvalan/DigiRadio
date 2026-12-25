// uses-cert: stamp-file GOLD A0A0-50AA-4C54-6900
/// @file
/// GET /: a small fake page, sent with its type and its encoding.

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "api/route_table.hpp"
#include "boot/http_constants.hpp"
#include "fake_esp_http_api.hpp"
#include "net_shell/page_source.hpp"
#include "net_shell/static_page_route.hpp"
#include "net_shell/stream_constants.hpp"
#include "page_answer_calls.hpp"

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

// uses-cert: stamp GOLD 1245-23B3-30DA-8E30
TEST(StaticPageRoute, ThePageIsSentAsGzipHtmlByteForByte)
{
    Rig rig;

    auto expected = net_shell_test::pageHeaderCalls(rig.page);
    expected.insert(expected.end(),
                    {"type:text/html", "header:Content-Encoding=gzip",
                     "chunk:" + rig.page.substr(0, kBlock),
                     "chunk:" + rig.page.substr(kBlock), "end"});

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

// uses-cert: stamp GOLD 4E18-BCA8-A99D-C20C
TEST(StaticPageRoute, TheETagTheBrowserHoldsGets304AndNoBody)
{
    Rig rig;
    rig.exchange.headers.emplace("If-None-Match",
                                 net_shell_test::quotedTagOf(rig.page));

    auto expected = net_shell_test::pageHeaderCalls(rig.page);
    expected.insert(expected.end(), {"status:304", "body:"});

    EXPECT_EQ(rig.calls(), expected);
    EXPECT_TRUE(rig.route.served());
}

// uses-cert: stamp GOLD BCCD-E9E7-A725-13E6
TEST(StaticPageRoute, AnotherETagGetsTheWholePage)
{
    Rig rig;
    rig.exchange.headers.emplace("If-None-Match", "\"00000000\"");

    const auto calls = rig.calls();

    ASSERT_FALSE(calls.empty());
    EXPECT_EQ(calls.back(), "end");
    EXPECT_EQ(calls.front(),
              "header:ETag=" + net_shell_test::quotedTagOf(rig.page));
}

namespace {

/// A source whose page changes at every call, as DoubleBufferedPage's
/// does when a page is staged: like it, a query that also counts.
// uses-cert: stamp GOLD D645-A7CE-2279-A27A
class ChangingSource final : public net_shell::ITaggedPageSource {
public:
    /// Two pages of different bytes.
    std::array<std::string, 2> pages{"first page", "second page"};
    /// How many times the route asked.
    mutable std::atomic<std::size_t> asked = 0;

    /// The next page, with its own tag.
    // uses-cert: stamp GOLD 32A9-ECD3-55FD-1CF5
    [[nodiscard]] net_shell::TaggedPage current() const noexcept override
    {
        const std::string& page = pages.at(asked.fetch_add(1) % pages.size());
        return {std::as_bytes(std::span{page}),
                net_shell_test::tagOf(page)};
    }
};

}  // namespace

// uses-cert: stamp GOLD 89E3-20AC-2473-F05D
TEST(StaticPageRoute, AsksTheSourceOnceAndSendsTheBytesOfThatTag)
{
    const ChangingSource source;
    net_shell::StaticPageRoute route{source};
    FakeHttpExchange exchange{std::string()};

    route.onRequest(exchange);

    EXPECT_EQ(source.asked, 1U);
    EXPECT_EQ(exchange.stream.calls,
              net_shell_test::wholePageCalls(source.pages.front()));
}
