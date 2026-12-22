// uses-cert: stamp-file GOLD F39A-D14A-3F9B-261D
/// @file
/// Route of a long endpoint.

#include "net_shell/long_route.hpp"

#include <utility>

#include "api/endpoint_answers.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/text_body.hpp"

namespace net_shell {

// uses-cert: stamp GOLD D65B-5D42-BC84-A951
LongRoute::LongRoute(api::ILongEndpoint& endpoint, ILongWorker& worker,
                     boot_shell::IDeferringApi& deferring,
                     const api::ApiRoute& route) noexcept
    : endpoint_(endpoint), worker_(worker), deferring_(deferring),
      route_(route)
{
}

// uses-cert: stamp GOLD E7D6-2650-0CEC-6DB4
void LongRoute::onRequest(boot_shell::IEspHttpExchange& exchange)
{
    auto body = boot_shell::readTextBody(exchange, block_, route_.maxBody);
    if (!body) {
        answerNow(exchange, body.error());
        return;
    }
    const boot::HttpRequest request{route_.method, route_.path,
                                    std::move(*body)};
    if (const auto refused = endpoint_.refusal(request)) {
        answerNow(exchange, *refused);
        return;
    }
    handOver(exchange, request);
}

/// Busy and Unavailable answer the same in every port domain.
// uses-cert: stamp GOLD 6EC1-7BFE-BBD9-2837
void LongRoute::handOver(boot_shell::IEspHttpExchange& exchange,
                         const boot::HttpRequest& request)
{
    const auto deferred = deferring_.defer(exchange);
    if (!deferred) {
        answerNow(exchange,
                  api::portFailureResponse(api::PortDomain::System,
                                           api::PortFailure::Unavailable));
        return;
    }
    const auto taken =
        worker_.submit(LongWork{endpoint_, **deferred, request});
    if (!taken) {
        boot_shell::replyAndRelease(
            **deferred, api::portFailureResponse(api::PortDomain::System,
                                                 taken.error()));
    }
    markServed();
}

// uses-cert: stamp GOLD A532-62B9-A5D1-B4C0
bool LongRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 9B26-A7AA-3528-FB0C
void LongRoute::answerNow(boot_shell::IEspHttpExchange& exchange,
                          const boot::HttpResponse& response)
{
    if (boot_shell::sendAnswer(exchange, response)) {
        markServed();
    }
}

// uses-cert: stamp GOLD 0E3D-C96D-B53F-3708
void LongRoute::markServed() noexcept
{
    served_.store(true, std::memory_order_relaxed);
}

}  // namespace net_shell
