// uses-cert: stamp-file GOLD 4B92-4FDC-5AC9-7270
/// @file
/// ESP-IDF forwarders of the held requests.

#include "boot_shell/idf_deferring_api.hpp"

#include <expected>
#include <new>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/http_answer.hpp"
#include "esp_http_server.h"

namespace boot_shell {

// uses-cert: stamp GOLD 4BA4-BB4A-3786-9B13
IdfDeferredExchange::IdfDeferredExchange(httpd_req* copy) noexcept
    : copy_(copy)
{
}

// uses-cert: stamp GOLD E2ED-69CE-5100-054C
EspResult<void> IdfDeferredExchange::reply(const boot::HttpResponse& response)
{
    IdfHttpExchange exchange(copy_);
    return exchange.reply(response.status, response.body);
}

// uses-cert: stamp GOLD 3824-A7C8-E5FD-41EA
void IdfDeferredExchange::release() noexcept
{
    static_cast<void>(httpd_req_async_handler_complete(copy_));
    delete this;
}

// uses-cert: stamp GOLD D972-A6B2-CE47-43B1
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
