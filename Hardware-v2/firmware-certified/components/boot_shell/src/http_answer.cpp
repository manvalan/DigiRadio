// uses-cert: stamp-file GOLD D39E-0300-87BC-1BD5
/// @file
/// Sends an endpoint answer: its status and its body; or a body in chunks.

#include "boot_shell/http_answer.hpp"

#include <algorithm>
#include <cstddef>
#include <span>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 28D6-657D-B50B-7589
bool sendAnswer(IEspHttpExchange& exchange,
                const boot::HttpResponse& response)
{
    return exchange.reply(response.status, response.body).has_value();
}

// uses-cert: stamp GOLD 5135-FB14-283D-BBEB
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
