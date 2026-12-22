// uses-cert: stamp-file GOLD 6186-0D7E-BD46-4001
/// @file
/// Route of a long endpoint.

#include "net_shell/long_route.hpp"

#include <utility>

#include "api/endpoint_answers.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/text_body.hpp"

namespace net_shell {

// uses-cert: stamp GOLD C334-1C27-C415-F18E
LongRoute::LongRoute(api::ILongEndpoint& endpoint, ILongWorker& worker,
                     boot_shell::IDeferringApi& deferring,
                     const api::ApiRoute& route) noexcept
    : endpoint_(endpoint), worker_(worker), deferring_(deferring),
      route_(route)
{
}

// uses-cert: stamp GOLD 7002-C2D1-2E0B-371D
void LongRoute::onRequest(boot_shell::IEspHttpExchange& exchange)
{
    auto body = boot_shell::readTextBody(exchange, block_, route_.maxBody);
    if (!body) {
        static_cast<void>(boot_shell::sendAnswer(exchange, body.error()));
        return;
    }
    const boot::HttpRequest request{route_.method, route_.path,
                                    std::move(*body)};
    if (const auto refused = endpoint_.refusal(request)) {
        static_cast<void>(boot_shell::sendAnswer(exchange, *refused));
        return;
    }
    handOver(exchange, request);
}

/// Busy and Unavailable answer the same in every port domain.
// uses-cert: stamp GOLD 260F-4D21-8E33-C84D
void LongRoute::handOver(boot_shell::IEspHttpExchange& exchange,
                         const boot::HttpRequest& request)
{
    const auto deferred = deferring_.defer(exchange);
    if (!deferred) {
        static_cast<void>(boot_shell::sendAnswer(
            exchange, api::portFailureResponse(
                          api::PortDomain::Audio,
                          api::PortFailure::Unavailable)));
        return;
    }
    const auto taken =
        worker_.submit(LongWork{endpoint_, **deferred, request});
    if (!taken) {
        boot_shell::replyAndRelease(
            **deferred, api::portFailureResponse(api::PortDomain::Audio,
                                                 taken.error()));
    }
}

}  // namespace net_shell
