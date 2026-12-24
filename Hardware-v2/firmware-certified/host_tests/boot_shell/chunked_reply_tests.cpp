// uses-cert: stamp-file GOLD B368-8760-AB44-4409
/// @file
/// Content type, headers and chunked body of an HTTP exchange.
#include <gtest/gtest.h>

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "boot_shell/content_constants.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/mime_type.hpp"
#include "fake_esp_http_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot_shell::ContentType;
using boot_shell_test::FakeHttpExchange;
using Calls = std::vector<std::string>;

/// The bytes of the streamed test body.
// uses-cert: stamp GOLD 7F49-15E8-13B1-BCC2
std::span<const std::byte> bodyBytes()
{
    return std::as_bytes(std::span(boot_shell_test::kChunkedBody));
}

/// Streams the test body in its blocks.
// uses-cert: stamp GOLD 82D0-045D-AA8E-DCA2
boot_shell::EspResult<void> stream(FakeHttpExchange& exchange)
{
    return boot_shell::sendChunked(exchange, bodyBytes(),
                                   boot_shell_test::kStreamBlockBytes);
}

// uses-cert: stamp GOLD 97AA-E1E7-59C7-3D64
TEST(ChunkedReply, TypeComesBeforeStatusAndBody)
{
    FakeHttpExchange exchange{""};

    ASSERT_TRUE(exchange.setContentType(ContentType::Json));
    ASSERT_TRUE(exchange.reply(boot::HttpStatus::Ok, "{}"));

    EXPECT_EQ(exchange.stream.calls,
              (Calls{"type:application/json", "status:200", "body:{}"}));
}

// uses-cert: stamp GOLD A967-2211-DAF5-1FA2
TEST(ChunkedReply, SendsHeadersThenEveryBlockThenTheFinalChunk)
{
    FakeHttpExchange exchange{""};
    ASSERT_TRUE(exchange.setContentType(ContentType::Html));
    ASSERT_TRUE(exchange.setHeader(boot_shell::kGzipEncoding));

    EXPECT_TRUE(stream(exchange));

    EXPECT_EQ(exchange.stream.calls,
              (Calls{"type:text/html", "header:Content-Encoding=gzip",
                     "chunk:ab", "chunk:cd", "chunk:e", "end"}));
}

// uses-cert: stamp GOLD 3C07-EAB7-E4C1-C15B
TEST(ChunkedReply, AFailedBlockStopsTheStreamWithoutTheFinalChunk)
{
    FakeHttpExchange exchange{""};
    exchange.stream.failingChunk = 1;

    const auto sent = stream(exchange);

    ASSERT_FALSE(sent);
    EXPECT_EQ(sent.error(), boot_shell::kEspFail);
    EXPECT_EQ(exchange.stream.calls, (Calls{"chunk:ab"}));
}

// uses-cert: stamp GOLD 9744-23C0-8291-A7DE
TEST(ChunkedReply, AnEmptyBodyIsOnlyTheFinalChunk)
{
    FakeHttpExchange exchange{""};

    EXPECT_TRUE(boot_shell::sendChunked(exchange, {},
                                        boot_shell_test::kStreamBlockBytes));

    EXPECT_EQ(exchange.stream.calls, (Calls{"end"}));
}

// uses-cert: stamp GOLD 2FBB-9A30-A396-6511
TEST(ChunkedReply, EveryContentTypeHasItsMimeType)
{
    EXPECT_STREQ(boot_shell::mimeTypeOf(ContentType::Json),
                 "application/json");
    EXPECT_STREQ(boot_shell::mimeTypeOf(ContentType::OctetStream),
                 "application/octet-stream");
    EXPECT_STREQ(boot_shell::mimeTypeOf(ContentType::Jpeg), "image/jpeg");
    EXPECT_STREQ(boot_shell::mimeTypeOf(ContentType::Png), "image/png");
}

}  // namespace
