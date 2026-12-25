// uses-cert: stamp-file GOLD 4E83-7BA8-FED0-C366
/// @file
/// Route of an endpoint: reads the body, builds the request, sends the answer.

#include "boot_shell/endpoint_route.hpp"

#include <atomic>
#include <cstddef>
#include <string>
#include <utility>
#include <string_view>

#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/text_body.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 3E54-3EF5-B22A-0FBF
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             core::Size<core::bytes> maxBody)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBody_(maxBody)
{
}

// uses-cert: stamp GOLD 9A7C-3F99-C801-3957
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD D94A-8671-2A17-2678
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readTextBody(exchange, block_, maxBody_);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(boot::HttpRequest{
        method_, path_, std::move(*body), exchange.queryText()});
}

// uses-cert: stamp GOLD FB03-1A11-E48E-A176
std::string_view EndpointRoute::path() const noexcept
{
    return path_;
}

// uses-cert: stamp GOLD F041-3F6C-F5B5-7438
bool EndpointRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
