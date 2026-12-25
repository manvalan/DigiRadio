// uses-cert: stamp-file GOLD EB40-5D03-9471-AB95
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

// uses-cert: stamp GOLD C148-3C36-4110-97F2
IdfHttpExchange::IdfHttpExchange(httpd_req* handed) noexcept
    : request(handed)
{
}

// uses-cert: stamp GOLD 11CE-8D07-3B8C-0656
std::string IdfHttpExchange::queryText() const
{
    const std::size_t length = httpd_req_get_url_query_len(request);
    if (length == 0) {
        return {};
    }
    std::string text(length + 1, '\0');
    if (httpd_req_get_url_query_str(request, text.data(), text.size()) !=
        kEspOk) {
        return {};
    }
    text.resize(length);
    return text;
}

// uses-cert: stamp GOLD 5A9C-C325-BD1F-F86F
std::size_t IdfHttpExchange::contentLength() const
{
    return request->content_len;
}

// uses-cert: stamp GOLD 690A-F70D-126E-2067
EspResult<void> IdfHttpExchange::readBody(std::span<std::uint8_t> buffer)
{
    const int received = httpd_req_recv(
        request, reinterpret_cast<char*>(buffer.data()),
        static_cast<std::size_t>(buffer.size()));
    tally_.bytes = received < 0 ? 0 : static_cast<std::size_t>(received);
    if (received < 0) {
        return std::unexpected(kEspFail);
    }
    return {};
}

// uses-cert: stamp GOLD E97B-1B3A-6BC8-F600
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD 8307-9199-395D-3845
EspResult<void> IdfHttpExchange::reply(boot::HttpStatus status,
                                       std::string_view body)
{
    const auto code = static_cast<std::uint16_t>(status);
    const std::string line(statusLineOf(code));
    const EspCode set = httpd_resp_set_status(request, line.c_str());
    if (set != kEspOk) {
        return std::unexpected(set);
    }
    return statusOf(httpd_resp_send(request, body.data(),
                                    static_cast<ssize_t>(body.size())));
}

// uses-cert: stamp GOLD 7923-2D60-3B7B-7B8B
EspResult<void> IdfHttpExchange::setContentType(ContentType type)
{
    return statusOf(httpd_resp_set_type(request, mimeTypeOf(type)));
}

// uses-cert: stamp GOLD 1902-1EEA-87DB-18AC
bool IdfHttpExchange::headerIs(const char* name,
                               std::string_view value) const
{
    const std::size_t length = httpd_req_get_hdr_value_len(request, name);
    if (length == 0 || length != value.size() ||
        length > kEntityTagMaxChars) {
        return false;
    }
    std::array<char, kEntityTagMaxChars + 1> found{};
    const EspCode read = httpd_req_get_hdr_value_str(
        request, name, found.data(), found.size());
    return read == kEspOk && std::string_view{found.data(), length} == value;
}

// uses-cert: stamp GOLD 97DC-B53B-8496-2D2B
EspResult<void> IdfHttpExchange::setEntityTag(std::string_view value)
{
    if (value.size() > kEntityTagMaxChars) {
        return std::unexpected(kEspFail);
    }
    entityTag_.fill('\0');
    std::ranges::copy(value, entityTag_.begin());
    return statusOf(httpd_resp_set_hdr(request, kEntityTagHeader,
                                       entityTag_.data()));
}

// uses-cert: stamp GOLD 9387-8A1E-FA0B-D2D0
EspResult<void> IdfHttpExchange::setHeader(HeaderField field)
{
    return statusOf(
        httpd_resp_set_hdr(request, field.name(), field.value()));
}

// uses-cert: stamp GOLD 5075-4762-4F5E-3F4D
EspResult<void> IdfHttpExchange::sendChunk(std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    return statusOf(httpd_resp_send_chunk(
        request, reinterpret_cast<const char*>(chunk.data()),
        static_cast<ssize_t>(chunk.size())));
}

// uses-cert: stamp GOLD F702-EB53-7904-AB26
EspResult<void> IdfHttpExchange::endChunks()
{
    return statusOf(httpd_resp_send_chunk(request, nullptr, 0));
}

}  // namespace boot_shell
