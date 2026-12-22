// uses-cert: stamp-file GOLD 5993-E751-D601-D01B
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

// uses-cert: stamp GOLD 8172-62D2-4D40-3664
UploadRoute::UploadRoute(boot::OtaEndpoint& upload) noexcept
    : upload_(upload)
{
}

// uses-cert: stamp GOLD A360-39A3-42B1-C135
void UploadRoute::onRequest(IEspHttpExchange& exchange)
{
    ExchangeBodyReader body(exchange, chunk_);
    if (sendAnswer(exchange, upload_.upload(body))) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 7D5E-64E7-DE5B-6FBE
bool UploadRoute::served() const noexcept
{
    return served_.load(std::memory_order_relaxed);
}

}  // namespace boot_shell
