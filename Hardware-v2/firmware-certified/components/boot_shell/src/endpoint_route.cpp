// uses-cert: stamp-file GOLD 24A1-4EC9-8EA7-899E
/// @file
/// Route of an endpoint: reads the body, builds the request, sends the answer.

#include "boot_shell/endpoint_route.hpp"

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

// uses-cert: stamp GOLD 7281-3DC1-43E8-CF2A
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path)
    : endpoint_(endpoint), method_(method), path_(path)
{
}

// uses-cert: stamp GOLD 48DC-F6FF-B33F-E1BD
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_ = true;
    }
}

// uses-cert: stamp GOLD 3336-A676-C95E-0D21
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readBody(exchange);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body)});
}

// uses-cert: stamp GOLD 5B57-9884-1D6C-464A
std::expected<std::string, boot::HttpResponse> EndpointRoute::readBody(
    IEspHttpExchange& exchange)
{
    if (exchange.contentLength() > kMaxRequestBodyBytes) {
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

// uses-cert: stamp GOLD BFF9-9337-B6BB-C11E
std::string_view EndpointRoute::path() const noexcept
{
    return path_;
}

// uses-cert: stamp GOLD 71FF-9A6A-F9C7-B85B
bool EndpointRoute::served() const noexcept
{
    return served_;
}

}  // namespace boot_shell
