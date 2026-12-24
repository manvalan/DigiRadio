// uses-cert: stamp-file GOLD 86A2-121F-935E-12D8
/// @file
/// The page route: the body limit, the type, the encoding and the blocks.

#include "net_shell/static_page_route.hpp"

#include "api/route_table.hpp"
#include "boot/byte_size.hpp"
#include "boot_shell/content_constants.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/shell_constants.hpp"
#include "net_shell/stream_constants.hpp"

namespace net_shell {

// uses-cert: stamp GOLD F440-A565-91AC-23DC
void StaticPageRoute::onRequest(boot_shell::IEspHttpExchange& exchange)
{
    const bool tooLong = boot::byteSize(exchange.contentLength()) >
                         api::kPageRoutes.front().maxBody;
    const bool sent =
        tooLong ? boot_shell::sendAnswer(
                      exchange, {boot::HttpStatus::PayloadTooLarge,
                                 boot_shell::kBodyTooLargeAnswer})
                : sendPage(exchange);
    if (sent) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 52D9-4B6E-479D-8BDD
bool StaticPageRoute::sendPage(boot_shell::IEspHttpExchange& exchange) const
{
    return exchange.setContentType(boot_shell::ContentType::Html) &&
           exchange.setHeader(boot_shell::kGzipEncoding) &&
           boot_shell::sendChunked(exchange, page_.page(), kPageChunkBytes);
}

}  // namespace net_shell
