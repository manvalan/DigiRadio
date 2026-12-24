// uses-cert: stamp-file GOLD C3CE-BDB6-014E-CAA9
/// @file
/// ESP-IDF forwarders of the held requests.

#include "boot_shell/idf_deferring_api.hpp"

#include <expected>
#include <new>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/http_answer.hpp"
#include "esp_http_server.h"

namespace boot_shell {

// uses-cert: stamp GOLD 511F-3E00-B9C8-FD63
IdfDeferredExchange::IdfDeferredExchange(httpd_req* copy) noexcept
    : copy_(copy)
{
}

// uses-cert: stamp GOLD A80B-A6F5-B972-EED6
EspResult<void> IdfDeferredExchange::reply(const boot::HttpResponse& response)
{
    IdfHttpExchange exchange(copy_);
    return exchange.reply(response.status, response.body);
}

// uses-cert: stamp GOLD 1FF4-B898-0EF6-EEBD
void IdfDeferredExchange::release() noexcept
{
    static_cast<void>(httpd_req_async_handler_complete(copy_));
    delete this;
}

// uses-cert: stamp GOLD 642B-3F45-B4FB-1B74
EspResult<IDeferredExchange*> IdfDeferringApi::defer(
    IEspHttpExchange& exchange)
{
    httpd_req_t* const request =
        static_cast<IdfHttpExchange&>(exchange).request();
    httpd_req_t* copy = nullptr;
    const esp_err_t begun = httpd_req_async_handler_begin(request, &copy);
    if (begun != ESP_OK) {
        return std::unexpected(begun);
    }
    auto* held = new (std::nothrow) IdfDeferredExchange(copy);
    if (held == nullptr) {
        static_cast<void>(httpd_req_async_handler_complete(copy));
        return std::unexpected(kEspErrNoMem);
    }
    return held;
}

}  // namespace boot_shell
