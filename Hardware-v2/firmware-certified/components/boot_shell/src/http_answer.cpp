// uses-cert: stamp-file GOLD 9DEB-7D88-8EA8-1A46
/// @file
/// Sends an endpoint answer: its status and its body; or a body in chunks.

#include "boot_shell/http_answer.hpp"

#include <algorithm>
#include <cstddef>
#include <span>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 2FE6-320D-0D46-5C04
bool sendAnswer(IEspHttpExchange& exchange,
                const boot::HttpResponse& response)
{
    return exchange.reply(response.status, response.body).has_value();
}

// uses-cert: stamp GOLD 3C3B-A9BD-3CEB-48D6
EspResult<void> sendChunked(IEspHttpExchange& exchange,
                            std::span<const std::byte> body,
                            core::Size<core::bytes> chunkSize)
{
    const std::size_t block = chunkSize.value();
    while (!body.empty()) {
        const std::size_t count = std::min(block, body.size());
        const auto sent = exchange.sendChunk(body.first(count));
        if (!sent) {
            return sent;
        }
        body = body.subspan(count);
    }
    return exchange.endChunks();
}

}  // namespace boot_shell
