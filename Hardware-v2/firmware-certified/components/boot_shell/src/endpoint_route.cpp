// uses-cert: stamp-file GOLD FD15-ACC2-A1F0-1B46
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

// uses-cert: stamp GOLD F0A5-5203-A61C-268A
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             std::size_t maxBodyBytes)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBodyBytes_(maxBodyBytes)
{
}

// uses-cert: stamp GOLD 3AAC-21FB-20CC-0185
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD F4B5-5F7D-5477-D8C7
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readBody(exchange);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body)});
}

// uses-cert: stamp GOLD BCB7-FB0E-6837-EF87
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

// uses-cert: stamp GOLD 9529-9388-2E21-2ABE
std::string_view EndpointRoute::path() const noexcept
{
    return path_;
}

// uses-cert: stamp GOLD 6525-C0EC-2C13-49DB
bool EndpointRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
