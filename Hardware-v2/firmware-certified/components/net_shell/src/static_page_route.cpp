// uses-cert: stamp-file GOLD 2A55-9E76-6D8A-2D27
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

// uses-cert: stamp GOLD 7590-8639-E45D-6CB2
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

// uses-cert: stamp GOLD F5F7-C7FB-D2C9-2E72
bool StaticPageRoute::sendPage(boot_shell::IEspHttpExchange& exchange) const
{
    return exchange.setContentType(boot_shell::ContentType::Html) &&
           exchange.setHeader(boot_shell::kGzipEncoding) &&
           boot_shell::sendChunked(exchange, page_, kPageChunkBytes);
}

}  // namespace net_shell
