// uses-cert: stamp-file GOLD 369F-3321-0869-096A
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

// uses-cert: stamp GOLD 0A99-A373-EDCE-EAB4
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD 0F3E-A5CF-0FB3-DD0A
httpd_req* IdfHttpExchange::request() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD E99F-C929-8043-C9B4
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 30D8-BD41-697A-C2AA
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

// uses-cert: stamp GOLD 6804-179C-7CCB-71D7
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD 9B18-168F-593F-F031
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

// uses-cert: stamp GOLD A95B-102F-1956-610A
EspResult<void> IdfHttpExchange::setContentType(ContentType type)
{
    return statusOf(httpd_resp_set_type(request_, mimeTypeOf(type)));
}

// uses-cert: stamp GOLD 85DE-BB51-1000-257D
bool IdfHttpExchange::headerIs(std::string_view name,
                               std::string_view value) const
{
    const std::string key(name);
    const std::size_t length =
        httpd_req_get_hdr_value_len(request_, key.c_str());
    if (length == 0 || length != value.size()) {
        return false;
    }
    std::string found(length + 1, '\0');
    const EspCode read = httpd_req_get_hdr_value_str(
        request_, key.c_str(), found.data(), found.size());
    found.resize(length);
    return read == kEspOk && found == value;
}

// uses-cert: stamp GOLD 64F4-28AD-DFD1-A02A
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

// uses-cert: stamp GOLD 4B63-DEA6-2E0A-C1E3
EspResult<void> IdfHttpExchange::setHeader(HeaderField field)
{
    return statusOf(
        httpd_resp_set_hdr(request_, field.name(), field.value()));
}

// uses-cert: stamp GOLD 36D8-60D1-CCF6-A2F9
EspResult<void> IdfHttpExchange::sendChunk(std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    return statusOf(httpd_resp_send_chunk(
        request_, reinterpret_cast<const char*>(chunk.data()),
        static_cast<ssize_t>(chunk.size())));
}

// uses-cert: stamp GOLD 46BB-1EFF-7E15-FE45
EspResult<void> IdfHttpExchange::endChunks()
{
    return statusOf(httpd_resp_send_chunk(request_, nullptr, 0));
}

}  // namespace boot_shell
