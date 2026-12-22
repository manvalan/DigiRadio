// uses-cert: stamp-file GOLD 9723-057C-DF1D-501B
/// @file
/// Sends an endpoint answer: its status and its body.

#include "boot_shell/http_answer.hpp"

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 2FE6-320D-0D46-5C04
bool sendAnswer(IEspHttpExchange& exchange,
                const boot::HttpResponse& response)
{
    return exchange.reply(response.status, response.body).has_value();
}

}  // namespace boot_shell
