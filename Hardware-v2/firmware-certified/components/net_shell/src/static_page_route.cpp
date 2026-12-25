// uses-cert: stamp-file GOLD 41C4-30C1-7573-89FA
/// @file
/// The page route: the body limit, the type, the encoding and the blocks.

#include "net_shell/static_page_route.hpp"

#include "api/route_table.hpp"
#include "boot/byte_size.hpp"
#include "boot_shell/content_constants.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/shell_constants.hpp"
#include "net_shell/stream_constants.hpp"

#include <string_view>

namespace net_shell {

// uses-cert: stamp GOLD 3A6B-5811-B91A-5FE8
void StaticPageRoute::onRequest(boot_shell::IEspHttpExchange& exchange)
{
    const bool tooLong = boot::byteSize(exchange.contentLength()) >
                         api::kPageRoutes.front().maxBody;
    const bool sent =
        tooLong ? boot_shell::sendAnswer(
                      exchange, {boot::HttpStatus::PayloadTooLarge,
                                 boot_shell::kBodyTooLargeAnswer})
                : answerPage(exchange);
    if (sent) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD A846-5C58-A92A-9B83
bool StaticPageRoute::answerPage(
    boot_shell::IEspHttpExchange& exchange) const
{
    const TaggedPage page = page_.current();
    const auto quoted = page.tag.quoted();
    const std::string_view tag{quoted.data(), quoted.size()};
    if (!exchange.setEntityTag(tag) ||
        !exchange.setHeader(boot_shell::kRevalidate)) {
        return false;
    }
    if (exchange.headerIs(boot_shell::kIfNoneMatch, tag)) {
        return exchange.reply(boot::HttpStatus::NotModified, {})
            .has_value();
    }
    return exchange.setContentType(boot_shell::ContentType::Html) &&
           exchange.setHeader(boot_shell::kGzipEncoding) &&
           boot_shell::sendChunked(exchange, page.bytes, kPageChunkBytes);
}

}  // namespace net_shell
