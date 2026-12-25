// uses-cert: stamp-file GOLD C551-E5CE-AB2B-6181
/// @file
/// Implementation of the fake HTTP server seam of the boot-shell tests.
#include "fake_esp_http_api.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "boot/http_types.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/mime_type.hpp"

namespace boot_shell_test {

// uses-cert: stamp GOLD EFD5-4B95-8B43-A551
FakeHttpExchange::FakeHttpExchange(std::string body)
{
    state.body = std::move(body);
}

// uses-cert: stamp GOLD 1B08-EB10-C620-85AE
std::size_t FakeHttpExchange::contentLength() const
{
    return state.body.size();
}

// uses-cert: stamp GOLD D1D4-AB9A-AC91-B9EA
boot_shell::EspResult<void> FakeHttpExchange::readBody(
    std::span<std::uint8_t> buffer)
{
    if (state.readFault != boot_shell::kEspOk) {
        return std::unexpected(state.readFault);
    }
    const std::size_t left = state.body.size() - state.position;
    const std::size_t count = left < buffer.size() ? left : buffer.size();
    for (std::size_t i = 0; i < count; ++i) {
        buffer[i] = static_cast<std::uint8_t>(state.body[state.position + i]);
    }
    state.position += count;
    state.bytesRead = count;
    return {};
}

// uses-cert: stamp GOLD 963D-4E98-A8B7-C640
std::size_t FakeHttpExchange::bytesRead() const
{
    return state.bytesRead;
}

// uses-cert: stamp GOLD 8820-76CC-6F49-AE64
boot_shell::EspResult<void> FakeHttpExchange::reply(boot::HttpStatus status,
                                                    std::string_view body)
{
    if (state.replyFault != boot_shell::kEspOk) {
        return std::unexpected(state.replyFault);
    }
    state.replyStatus = static_cast<std::uint16_t>(status);
    state.replyBody = std::string(body);
    stream.calls.push_back("status:" + std::to_string(state.replyStatus));
    stream.calls.push_back("body:" + state.replyBody);
    return {};
}

// uses-cert: stamp GOLD 728B-5C4D-DAF5-AB2B
boot_shell::EspResult<void> FakeHttpExchange::setContentType(
    boot_shell::ContentType type)
{
    stream.calls.push_back(std::string("type:") +
                           boot_shell::mimeTypeOf(type));
    return {};
}

// uses-cert: stamp GOLD 5231-D8D0-141F-A3C8
bool FakeHttpExchange::headerIs(const char* name,
                                std::string_view value) const
{
    const auto found = headers.find(std::string_view{name});
    return found != headers.end() && found->second == value;
}

// uses-cert: stamp GOLD 124A-9922-34E3-3B31
boot_shell::EspResult<void> FakeHttpExchange::setEntityTag(
    std::string_view value)
{
    stream.calls.push_back("header:ETag=" + std::string(value));
    return {};
}

// uses-cert: stamp GOLD 8137-CD80-54AB-7D95
boot_shell::EspResult<void> FakeHttpExchange::setHeader(
    boot_shell::HeaderField field)
{
    stream.calls.push_back(std::string("header:") + field.name() + "=" +
                           field.value());
    return {};
}

// uses-cert: stamp GOLD 91CC-064F-3D78-BB85
boot_shell::EspResult<void> FakeHttpExchange::sendChunk(
    std::span<const std::byte> chunk)
{
    if (chunk.empty()) {
        return {};
    }
    if (stream.failingChunk == stream.chunks) {
        return std::unexpected(boot_shell::kEspFail);
    }
    ++stream.chunks;
    const auto* text = reinterpret_cast<const char*>(chunk.data());
    stream.calls.push_back("chunk:" + std::string(text, chunk.size()));
    return {};
}

// uses-cert: stamp GOLD 8DFA-117D-D90C-F188
boot_shell::EspResult<void> FakeHttpExchange::endChunks()
{
    stream.calls.emplace_back("end");
    return {};
}

// uses-cert: stamp GOLD 1F66-3C94-3264-ACBF
boot_shell::EspResult<void> FakeEspHttpApi::start(std::uint16_t port)
{
    if (state.faults.start != boot_shell::kEspOk) {
        return std::unexpected(state.faults.start);
    }
    state.listening = true;
    state.port = port;
    return {};
}

// uses-cert: stamp GOLD B8EC-523C-AEDC-EBA3
boot_shell::EspResult<void> FakeEspHttpApi::registerRoute(
    std::string_view path, boot::HttpMethod method,
    boot_shell::IEspHttpHandler& handler)
{
    if (state.faults.route != boot_shell::kEspOk) {
        return std::unexpected(state.faults.route);
    }
    state.routes.push_back(HttpState::Route{std::string(path), method,
                                            &handler});
    return {};
}

// uses-cert: stamp GOLD 5D10-1447-2820-84AF
boot_shell::EspResult<std::uint16_t> FakeEspHttpApi::requestStatus(
    std::uint16_t port, std::string_view path) const
{
    if (!state.listening || port != state.port) {
        return std::unexpected(boot_shell::kEspErrNotFound);
    }
    FakeHttpExchange exchange{std::string()};
    return deliver(boot::HttpMethod::Get, path, exchange);
}

// uses-cert: stamp GOLD 0021-986F-EB20-9DED
boot_shell::EspResult<std::uint16_t> FakeEspHttpApi::deliver(
    boot::HttpMethod method, std::string_view path,
    FakeHttpExchange& exchange) const
{
    for (const HttpState::Route& route : state.routes) {
        if (route.method == method && route.path == path) {
            route.handler->onRequest(exchange);
            if (exchange.state.replyStatus == 0) {
                return std::unexpected(boot_shell::kEspErrNotFound);
            }
            return exchange.state.replyStatus;
        }
    }
    return std::unexpected(boot_shell::kEspErrNotFound);
}

}  // namespace boot_shell_test
