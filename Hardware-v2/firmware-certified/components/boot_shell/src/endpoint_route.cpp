// uses-cert: stamp-file GOLD D944-18C2-41AB-CF8C
/// @file
/// Route of an endpoint: reads the body, builds the request, sends the answer.

#include "boot_shell/endpoint_route.hpp"

#include <atomic>
#include <cstddef>
#include <expected>
#include <string>
#include <utility>
#include <string_view>

#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 4B8C-04C0-1826-29D5
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             std::size_t maxBodyBytes)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBodyBytes_(maxBodyBytes)
{
}

// uses-cert: stamp GOLD 319C-297C-7D91-5CCA
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 5539-4F84-216C-E340
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readBody(exchange);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body)});
}

// uses-cert: stamp GOLD 628C-1859-6563-F69C
std::expected<std::string, boot::HttpResponse> EndpointRoute::readBody(
    IEspHttpExchange& exchange)
{
    if (exchange.contentLength() > maxBodyBytes_) {
        return std::unexpected(boot::HttpResponse{
            boot::HttpStatus::PayloadTooLarge, kBodyTooLargeAnswer});
    }
    ExchangeBodyReader reader(exchange, block_);
    std::string text;
    while (!reader.atEnd()) {
        if (!reader.readChunk().has_value()) {
            return std::unexpected(boot::HttpResponse{
                boot::HttpStatus::BadRequest, kBodyUnreadableAnswer});
        }
        const auto chunk = reader.chunk();
        text.append(chunk.begin(), chunk.end());
    }
    return text;
}

// uses-cert: stamp GOLD 1A2D-2203-939C-98B6
bool EndpointRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
