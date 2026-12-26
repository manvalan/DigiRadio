// uses-cert: stamp-file GOLD 4250-6B00-9B3A-C30B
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

// uses-cert: stamp GOLD B0CE-A750-2704-3B02
FakeHttpExchange::FakeHttpExchange(std::string body)
{
    state.body = std::move(body);
}

// uses-cert: stamp GOLD 4199-7084-0BFE-08CF
std::size_t FakeHttpExchange::contentLength() const
{
    return state.body.size();
}

// uses-cert: stamp GOLD 28E6-F25E-FB83-CCBC
std::string FakeHttpExchange::queryText() const
{
    return query;
}

// uses-cert: stamp GOLD 1CED-B64E-0D75-F27D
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

// uses-cert: stamp GOLD 5A9A-DDC4-CDA8-7902
std::size_t FakeHttpExchange::bytesRead() const
{
    return state.bytesRead;
}

// uses-cert: stamp GOLD 288D-BD3D-A701-1E1E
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

// uses-cert: stamp GOLD EC2B-DB3F-403F-234B
boot_shell::EspResult<void> FakeHttpExchange::setContentType(
    boot_shell::ContentType type)
{
    stream.calls.push_back(std::string("type:") +
                           boot_shell::mimeTypeOf(type));
    return {};
}

// uses-cert: stamp GOLD B45C-B408-2603-0E6F
bool FakeHttpExchange::headerIs(const char* name,
                                std::string_view value) const
{
    const auto found = headers.find(std::string_view{name});
    return found != headers.end() && found->second == value;
}

// uses-cert: stamp GOLD 9023-B136-2D35-C8A1
boot_shell::EspResult<void> FakeHttpExchange::setEntityTag(
    std::string_view value)
{
    stream.calls.push_back("header:ETag=" + std::string(value));
    return {};
}

// uses-cert: stamp GOLD 5766-1EF8-1F0B-34B1
boot_shell::EspResult<void> FakeHttpExchange::setHeader(
    boot_shell::HeaderField field)
{
    stream.calls.push_back(std::string("header:") + field.name() + "=" +
                           field.value());
    return {};
}

// uses-cert: stamp GOLD AE3F-367F-4511-697F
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

// uses-cert: stamp GOLD 3422-61CF-5478-F33B
boot_shell::EspResult<void> FakeHttpExchange::endChunks()
{
    stream.calls.emplace_back("end");
    return {};
}

// uses-cert: stamp GOLD 1D59-E4D2-625C-B1E1
boot_shell::EspResult<void> FakeEspHttpApi::start(std::uint16_t port)
{
    ++state.starts;
    if (state.faults.start != boot_shell::kEspOk) {
        return std::unexpected(state.faults.start);
    }
    if (state.listening) {
        return std::unexpected(boot_shell::kEspFail);
    }
    state.listening = true;
    state.port = port;
    return {};
}

// uses-cert: stamp GOLD 8784-0651-AAFE-05DE
boot_shell::EspResult<void> FakeEspHttpApi::registerRoute(
    std::string_view path, boot::HttpMethod method,
    boot_shell::IEspHttpHandler& handler)
{
    if (state.faults.route != boot_shell::kEspOk) {
        return std::unexpected(state.faults.route);
    }
    if (state.faults.routeSlots == state.routes.size()) {
        return std::unexpected(boot_shell::kEspFail);
    }
    for (const HttpState::Route& route : state.routes) {
        if (route.method == method && route.path == path) {
            return std::unexpected(boot_shell::kEspFail);
        }
    }
    state.routes.push_back(HttpState::Route{std::string(path), method,
                                            &handler});
    return {};
}

// uses-cert: stamp GOLD C1FF-AA18-188D-ED16
boot_shell::EspResult<std::uint16_t> FakeEspHttpApi::requestStatus(
    std::uint16_t port, std::string_view path) const
{
    ++state.loopbacks;
    if (!state.listening || port != state.port) {
        return std::unexpected(boot_shell::kEspErrNotFound);
    }
    FakeHttpExchange exchange{std::string()};
    return deliver(boot::HttpMethod::Get, path, exchange);
}

// uses-cert: stamp GOLD E831-4A60-5066-3B23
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
