// uses-cert: stamp-file GOLD ADD7-9CD4-C6BD-D9BC
/// @file
/// ESP-IDF forwarders of one HTTP exchange. The reply uses the status line
/// table of the boot shell; the reads and the sends are single ESP-IDF calls.

#include "boot_shell/idf_http_exchange.hpp"

#include <array>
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
#include "boot_shell/shell_constants.hpp"
#include "esp_http_server.h"

namespace boot_shell {

// uses-cert: stamp GOLD C7BB-668A-6553-D377
IdfHttpExchange::IdfHttpExchange(httpd_req* request) noexcept
    : request_(request)
{
}

// uses-cert: stamp GOLD 2EC0-7C7C-2602-EB6B
httpd_req* IdfHttpExchange::request() const noexcept
{
    return request_;
}

// uses-cert: stamp GOLD 0E0F-E5DA-61EA-7FD8
std::size_t IdfHttpExchange::contentLength() const
{
    return request_->content_len;
}

// uses-cert: stamp GOLD 4715-AEBF-EC52-74A0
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

// uses-cert: stamp GOLD FFF9-6F78-28B1-8FCE
std::size_t IdfHttpExchange::bytesRead() const
{
    return tally_.bytes;
}

// uses-cert: stamp GOLD 23F3-9A13-9A28-BF61
std::string IdfHttpExchange::queryText() const
{
    std::array<char, kQueryBytes> text{};
    if (httpd_req_get_url_query_str(request_, text.data(), text.size()) !=
        kEspOk) {
        return {};
    }
    return std::string(text.data());
}

// uses-cert: stamp GOLD C5FD-21D5-2EAE-35C8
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

// uses-cert: stamp GOLD 472A-A099-6159-6362
EspResult<void> IdfHttpExchange::setContentType(ContentType type)
{
    return statusOf(httpd_resp_set_type(request_, mimeTypeOf(type)));
}

// uses-cert: stamp GOLD 1262-E24B-2416-8E4E
EspResult<void> IdfHttpExchange::setHeader(HeaderField field)
{
    return statusOf(
        httpd_resp_set_hdr(request_, field.name(), field.value()));
}

// uses-cert: stamp GOLD E732-39B1-C95E-93A8
EspResult<void> IdfHttpExchange::sendChunk(std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    return statusOf(httpd_resp_send_chunk(
        request_, reinterpret_cast<const char*>(chunk.data()),
        static_cast<ssize_t>(chunk.size())));
}

// uses-cert: stamp GOLD 9087-4643-3DCB-F1CD
EspResult<void> IdfHttpExchange::endChunks()
{
    return statusOf(httpd_resp_send_chunk(request_, nullptr, 0));
}

}  // namespace boot_shell
