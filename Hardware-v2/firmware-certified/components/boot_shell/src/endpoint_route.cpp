// uses-cert: stamp-file GOLD 1A12-9B86-3D7C-30D2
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

// uses-cert: stamp GOLD 5C0B-36DF-A2E3-A69E
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             core::Size<core::bytes> maxBody)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBody_(maxBody)
{
}

// uses-cert: stamp GOLD 381F-DDCB-D4D3-0C18
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD E7C8-A9D4-B259-E39E
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readTextBody(exchange, block_, maxBody_);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body)});
}

// uses-cert: stamp GOLD 6D86-DDCF-263C-9383
bool EndpointRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
