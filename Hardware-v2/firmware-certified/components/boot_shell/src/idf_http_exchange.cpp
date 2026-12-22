// uses-cert: stamp-file GOLD 6CC9-2F98-8689-08EE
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

// uses-cert: stamp GOLD 3BA3-C4B6-E708-8F10
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD D937-C660-C6AD-1316
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 5B06-767E-4533-C667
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

// uses-cert: stamp GOLD 8861-19DF-4F9B-FF99
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD 195A-60A7-F14A-720D
EspResult<void> IdfHttpExchange::reply(boot::HttpStatus status,
                                       std::string_view body)
{
    const auto code = static_cast<std::uint16_t>(status);
    const std::string line(statusLineOf(code));
    const EspCode set = httpd_resp_set_status(request_, line.c_str());
    if (set != kEspOk) {
        return std::unexpected(set);
    }
    return statusOf(httpd_resp_send(request_, body.data(),
                                    static_cast<ssize_t>(body.size())));
}

}  // namespace boot_shell
