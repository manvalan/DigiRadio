// uses-cert: stamp-file GOLD 5C64-DA64-A2B6-FE19
/// @file
/// ESP-IDF forwarders of one HTTP exchange. The reply uses the status line
/// table of the boot shell; the reads and the sends are single ESP-IDF calls.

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
#include "boot_shell/mime_type.hpp"
#include "esp_http_server.h"

namespace boot_shell {

// uses-cert: stamp GOLD 3B99-C4E3-15EB-FADD
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD 01A0-1BD1-4710-657A
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 62FC-65E1-4AB6-2A3E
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

// uses-cert: stamp GOLD 7104-413D-03FC-97A0
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD FF2C-F4A8-F327-670C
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

// uses-cert: stamp GOLD 5EBA-6CC8-A076-42B6
EspResult<void> IdfHttpExchange::setContentType(ContentType type)
{
    return statusOf(httpd_resp_set_type(request_, mimeTypeOf(type)));
}

// uses-cert: stamp GOLD AE71-BF14-BD0A-289D
EspResult<void> IdfHttpExchange::setHeader(HeaderField field)
{
    return statusOf(
        httpd_resp_set_hdr(request_, field.name(), field.value()));
}

// uses-cert: stamp GOLD 60AE-961D-681F-FC3B
EspResult<void> IdfHttpExchange::sendChunk(std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    return statusOf(httpd_resp_send_chunk(
        request_, reinterpret_cast<const char*>(chunk.data()),
        static_cast<ssize_t>(chunk.size())));
}

// uses-cert: stamp GOLD 34B3-126E-E099-2DCE
EspResult<void> IdfHttpExchange::endChunks()
{
    return statusOf(httpd_resp_send_chunk(request_, nullptr, 0));
}

}  // namespace boot_shell
