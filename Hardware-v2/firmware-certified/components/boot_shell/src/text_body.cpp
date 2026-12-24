// uses-cert: stamp-file GOLD C131-8988-9BBC-FF66
/// @file
/// Reads the whole text body of a request.

#include "boot_shell/text_body.hpp"

#include <string>

#include "boot/byte_size.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD EDE8-C1F1-F2F8-E924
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
