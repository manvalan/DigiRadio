// uses-cert: stamp-file GOLD A909-F590-F068-5369
/// @file
/// Route of an endpoint: reads the body, builds the request, sends the answer.

#include "boot_shell/endpoint_route.hpp"

#include <atomic>
#include <cstddef>
#include <expected>
#include <string>
#include <utility>
#include <string_view>

#include "boot/byte_size.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD CFE8-48EA-50AD-C0B5
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             core::Size<core::bytes> maxBody)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBody_(maxBody)
{
}

// uses-cert: stamp GOLD 1FA6-48EC-2D42-6440
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 4261-7225-0395-438E
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readBody(exchange);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body)});
}

// uses-cert: stamp GOLD 51BC-7E96-7860-AB56
std::expected<std::string, boot::HttpResponse> EndpointRoute::readBody(
    IEspHttpExchange& exchange)
{
    if (boot::byteSize(exchange.contentLength()) > maxBody_) {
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

// uses-cert: stamp GOLD 6AD9-067D-4A4F-F4CF
bool EndpointRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
