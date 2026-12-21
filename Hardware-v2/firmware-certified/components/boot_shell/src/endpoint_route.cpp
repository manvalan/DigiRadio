// uses-cert: stamp-file GOLD AC9D-AA84-7980-AAB3
/// @file
/// Route of an endpoint without a body: builds the request, sends the answer.

#include "boot_shell/endpoint_route.hpp"

#include <string>
#include <string_view>

#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/http_answer.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 56DF-A4A8-9BA0-A806
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path)
    : endpoint_(endpoint), method_(method), path_(path)
{
}

// uses-cert: stamp GOLD C117-B134-039D-7D13
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    const boot::HttpRequest request{method_, path_, std::string()};
    if (sendAnswer(exchange, endpoint_.handle(request))) {
        served_ = true;
    }
}

// uses-cert: stamp GOLD 3691-9229-1C0D-B656
bool EndpointRoute::served() const noexcept
{
    return served_;
}

}  // namespace boot_shell
