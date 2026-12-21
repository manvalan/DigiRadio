// uses-cert: stamp-file GOLD DEB1-9BFC-289A-FF09
/// @file
/// Route of an endpoint: reads the body, builds the request, sends the answer.

#include "boot_shell/endpoint_route.hpp"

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

// uses-cert: stamp GOLD A79B-60E9-D20B-020C
EndpointRoute::EndpointRoute(boot::IEndpoint& endpoint,
                             boot::HttpMethod method, std::string_view path,
                             std::size_t maxBodyBytes)
    : endpoint_(endpoint), method_(method), path_(path),
      maxBodyBytes_(maxBodyBytes)
{
}

// uses-cert: stamp GOLD 2F29-F411-7339-2EB2
void EndpointRoute::onRequest(IEspHttpExchange& exchange)
{
    if (sendAnswer(exchange, answerFor(exchange))) {
        served_ = true;
    }
}

// uses-cert: stamp GOLD 7043-4900-0FB6-855B
boot::HttpResponse EndpointRoute::answerFor(IEspHttpExchange& exchange)
{
    auto body = readBody(exchange);
    if (!body.has_value()) {
        return body.error();
    }
    return endpoint_.handle(
        boot::HttpRequest{method_, path_, std::move(*body)});
}

// uses-cert: stamp GOLD C3AA-AE6E-9252-BC2C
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

// uses-cert: stamp GOLD 34D3-B541-FAED-8C2C
std::string_view EndpointRoute::path() const noexcept
{
    return path_;
}

// uses-cert: stamp GOLD 4D98-E54D-E984-4EA2
bool EndpointRoute::served() const noexcept
{
    return served_;
}

}  // namespace boot_shell
