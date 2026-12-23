// uses-cert: stamp-file GOLD FD41-EA9B-E9E1-47B2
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

// uses-cert: stamp GOLD 6E28-4997-3AB1-A60D
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             core::Size<core::bytes> maxBody)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBody_(maxBody)
{
}

// uses-cert: stamp GOLD 51DF-58E4-8479-D877
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD DFFD-9150-C8FD-4483
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readTextBody(exchange, block_, maxBody_);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body),
                          exchange.queryText()});
}

// uses-cert: stamp GOLD 91B1-DA1E-4ED9-4E27
std::string_view EndpointRoute::path() const noexcept
{
    return path_;
}

// uses-cert: stamp GOLD CF8D-EC95-112A-DBA2
bool EndpointRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
