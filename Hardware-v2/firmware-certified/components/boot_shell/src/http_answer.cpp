// uses-cert: stamp-file GOLD D1AA-5521-D650-607F
/// @file
/// Sends an endpoint answer: status as the number the wire carries, and body.

#include "boot_shell/http_answer.hpp"

#include <cstdint>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 44FE-39FA-CF4E-61F8
bool sendAnswer(IEspHttpExchange& exchange,
                const boot::HttpResponse& response)
{
    const auto statusCode = static_cast<std::uint16_t>(response.status);
    return exchange.reply(statusCode, response.body).has_value();
}

}  // namespace boot_shell
