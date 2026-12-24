// uses-cert: stamp-file GOLD 28C2-8D1E-13AA-6ABD
/// @file
/// Route of a long endpoint.

#include "net_shell/long_route.hpp"

#include <utility>

#include "api/endpoint_answers.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/text_body.hpp"

namespace net_shell {

// uses-cert: stamp GOLD 05D3-AB9D-238D-CAE0
LongRoute::LongRoute(api::ILongEndpoint& endpoint, ILongWorker& worker,
                     boot_shell::IDeferringApi& deferring,
                     const api::ApiRoute& route) noexcept
    : endpoint_(endpoint), worker_(worker), deferring_(deferring),
      route_(route)
{
}

// uses-cert: stamp GOLD EAC7-A8DF-F137-A80D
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
// uses-cert: stamp GOLD 4F11-9EF6-E63D-E80F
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

// uses-cert: stamp GOLD 1527-0F87-0AE4-DE20
bool LongRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 76D2-1DAE-485F-8425
void LongRoute::answerNow(boot_shell::IEspHttpExchange& exchange,
                          const boot::HttpResponse& response)
{
    if (boot_shell::sendAnswer(exchange, response)) {
        markServed();
    }
}

// uses-cert: stamp GOLD 235E-02B5-4222-ED35
void LongRoute::markServed() noexcept
{
    served_.store(true, std::memory_order_relaxed);
}

}  // namespace net_shell
