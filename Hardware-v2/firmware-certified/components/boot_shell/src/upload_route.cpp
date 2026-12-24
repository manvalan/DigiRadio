// uses-cert: stamp-file GOLD 2339-839F-DB08-A21F
/// @file
/// OTA upload route: the body is read block by block into the route's storage.

#include "boot_shell/upload_route.hpp"

#include <atomic>

#include "boot/http_types.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "boot_shell/http_answer.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD AF0D-8C8A-CE65-FF7E
UploadRoute::UploadRoute(boot::OtaEndpoint& upload) noexcept
    : upload_(upload)
{
}

// uses-cert: stamp GOLD D89C-3E6E-95C8-8E6B
void UploadRoute::onRequest(IEspHttpExchange& exchange)
{
    ExchangeBodyReader body(exchange, chunk_);
    if (sendAnswer(exchange, upload_.upload(body))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 52A8-F0C9-E75C-853C
bool UploadRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
