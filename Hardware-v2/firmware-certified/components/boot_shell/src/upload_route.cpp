// uses-cert: stamp-file GOLD 179F-B63F-9768-2A31
/// @file
/// OTA upload route: the body is read block by block into the route's storage.

#include "boot_shell/upload_route.hpp"

#include "boot/http_types.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "boot_shell/http_answer.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 7865-31BA-D964-FEB6
UploadRoute::UploadRoute(boot::OtaEndpoint& upload) noexcept
    : upload_(upload)
{
}

// uses-cert: stamp GOLD 8957-2B9E-AF4B-7F8E
void UploadRoute::onRequest(IEspHttpExchange& exchange)
{
    ExchangeBodyReader body(exchange, chunk_);
    if (sendAnswer(exchange, upload_.upload(body))) {
        served_ = true;
    }
}

// uses-cert: stamp GOLD CAE2-AFA1-1ADD-4C6A
bool UploadRoute::served() const noexcept
{
    return served_;
}

}  // namespace boot_shell
