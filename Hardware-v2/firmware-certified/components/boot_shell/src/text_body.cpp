// uses-cert: stamp-file GOLD 2A79-F75F-9944-23F2
/// @file
/// Reads the whole text body of a request.

#include "boot_shell/text_body.hpp"

#include <string>

#include "boot/byte_size.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD FEA5-CAC6-D6A3-D326
std::expected<std::string, boot::HttpResponse> readTextBody(
    IEspHttpExchange& exchange, std::span<std::uint8_t> block,
    core::Size<core::bytes> limit)
{
    if (boot::byteSize(exchange.contentLength()) > limit) {
        return std::unexpected(boot::HttpResponse{
            boot::HttpStatus::PayloadTooLarge, kBodyTooLargeAnswer});
    }
    ExchangeBodyReader reader(exchange, block);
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

}  // namespace boot_shell
