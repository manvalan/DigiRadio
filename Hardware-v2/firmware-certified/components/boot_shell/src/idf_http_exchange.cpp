// uses-cert: stamp-file GOLD F9B0-69C4-956F-6E9A
/// @file
/// ESP-IDF forwarders of one HTTP exchange. The reply uses the status line
/// table of the boot shell; the reads and the sends are single ESP-IDF calls.

#include "boot_shell/idf_http_exchange.hpp"

#include <algorithm>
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

// uses-cert: stamp GOLD 6D13-57A8-6166-8647
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD C7E6-3B1A-8FB8-AFB2
httpd_req* IdfHttpExchange::request() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD 637E-30C7-F731-0176
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 69E8-8955-406D-971A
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

// uses-cert: stamp GOLD 8B01-CD74-8C28-4348
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD 8041-BBA5-103D-024D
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

// uses-cert: stamp GOLD 8E67-C729-8B7F-7A5F
EspResult<void> IdfHttpExchange::setContentType(ContentType type)
{
    return statusOf(httpd_resp_set_type(request_, mimeTypeOf(type)));
}

// uses-cert: stamp GOLD 9E9A-B1AC-8F38-5874
bool IdfHttpExchange::headerIs(const char* name,
                               std::string_view value) const
{
    const std::size_t length = httpd_req_get_hdr_value_len(request_, name);
    if (length == 0 || length != value.size() ||
        length > kEntityTagMaxChars) {
        return false;
    }
    std::array<char, kEntityTagMaxChars + 1> found{};
    const EspCode read = httpd_req_get_hdr_value_str(
        request_, name, found.data(), found.size());
    return read == kEspOk && std::string_view{found.data(), length} == value;
}

// uses-cert: stamp GOLD 0087-D724-92AC-0E81
EspResult<void> IdfHttpExchange::setEntityTag(std::string_view value)
{
    if (value.size() > kEntityTagMaxChars) {
        return std::unexpected(kEspFail);
    }
    entityTag_.fill('\0');
    std::ranges::copy(value, entityTag_.begin());
    return statusOf(httpd_resp_set_hdr(request_, kEntityTagHeader,
                                       entityTag_.data()));
}

// uses-cert: stamp GOLD 4B36-66D9-70FE-67F2
EspResult<void> IdfHttpExchange::setHeader(HeaderField field)
{
    return statusOf(
        httpd_resp_set_hdr(request_, field.name(), field.value()));
}

// uses-cert: stamp GOLD 9FBC-7580-DBF5-5A49
EspResult<void> IdfHttpExchange::sendChunk(std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    return statusOf(httpd_resp_send_chunk(
        request_, reinterpret_cast<const char*>(chunk.data()),
        static_cast<ssize_t>(chunk.size())));
}

// uses-cert: stamp GOLD 96D6-EC85-69A5-E207
EspResult<void> IdfHttpExchange::endChunks()
{
    return statusOf(httpd_resp_send_chunk(request_, nullptr, 0));
}

}  // namespace boot_shell
