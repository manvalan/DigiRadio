// uses-cert: stamp-file GOLD 3B3A-2910-3002-5A56
/// @file
/// ESP-IDF forwarders of one HTTP exchange. The reply uses the status line
/// table of the boot shell; the reads and the send are single ESP-IDF calls.

#include "boot_shell/idf_http_exchange.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/http_status_line.hpp"
#include "esp_http_server.h"

namespace boot_shell {

// uses-cert: stamp GOLD 4B16-CE41-3B0B-B6E0
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD 4C39-9B61-0F50-E122
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 56FF-27D1-2634-02CF
EspResult<void> IdfHttpExchange::readBody(std::span<std::uint8_t> buffer)
{
    const int received = httpd_req_recv(
        request_, reinterpret_cast<char*>(buffer.data()),
        static_cast<std::size_t>(buffer.size()));
    tally_.bytes = received < 0 ? 0 : static_cast<std::size_t>(received);
    if (received < 0) {
        return std::unexpected(kEspFail);
    }
    return {};
}

// uses-cert: stamp GOLD 7746-A1B8-6A2D-32BA
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD 28D7-7ED5-A907-8FFD
EspResult<void> IdfHttpExchange::reply(std::uint16_t statusCode,
                                       std::string_view body)
{
    const std::string line(statusLineOf(statusCode));
    const EspCode status = httpd_resp_set_status(request_, line.c_str());
    if (status != kEspOk) {
        return std::unexpected(status);
    }
    return statusOf(httpd_resp_send(request_, body.data(),
                                    static_cast<ssize_t>(body.size())));
}

}  // namespace boot_shell
