// uses-cert: stamp-file GOLD F559-CE91-02BA-DF8C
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

// uses-cert: stamp GOLD 4B08-137C-3E34-BED5
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD FE0A-B7B4-5116-B50C
httpd_req* IdfHttpExchange::request() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD 1082-98D8-50E0-6A7B
std::string IdfHttpExchange::queryText() const
{
    const std::size_t length = httpd_req_get_url_query_len(request_);
    if (length == 0) {
        return {};
    }
    std::string text(length + 1, '\0');
    if (httpd_req_get_url_query_str(request_, text.data(), text.size()) !=
        kEspOk) {
        return {};
    }
    text.resize(length);
    return text;
}

// uses-cert: stamp GOLD 7CB1-DC5D-25FE-6AB5
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 8775-C34E-56C4-CDBF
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

// uses-cert: stamp GOLD C5FF-E269-39B2-E397
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD D38C-A787-469D-0EFD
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

// uses-cert: stamp GOLD 799B-BFC4-AF29-B1D9
EspResult<void> IdfHttpExchange::setContentType(ContentType type)
{
    return statusOf(httpd_resp_set_type(request_, mimeTypeOf(type)));
}

// uses-cert: stamp GOLD 9D33-67CA-BA70-41A6
EspResult<void> IdfHttpExchange::setHeader(HeaderField field)
{
    return statusOf(
        httpd_resp_set_hdr(request_, field.name(), field.value()));
}

// uses-cert: stamp GOLD 2662-EA26-8AA9-2800
EspResult<void> IdfHttpExchange::sendChunk(std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    return statusOf(httpd_resp_send_chunk(
        request_, reinterpret_cast<const char*>(chunk.data()),
        static_cast<ssize_t>(chunk.size())));
}

// uses-cert: stamp GOLD 0B9A-BD96-2AFD-78E8
EspResult<void> IdfHttpExchange::endChunks()
{
    return statusOf(httpd_resp_send_chunk(request_, nullptr, 0));
}

}  // namespace boot_shell
