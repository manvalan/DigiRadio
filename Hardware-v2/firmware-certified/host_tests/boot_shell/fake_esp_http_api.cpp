// uses-cert: stamp-file GOLD 90AD-A120-6C41-BF92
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

// uses-cert: stamp GOLD 80B7-0548-2D0F-B499
FakeHttpExchange::FakeHttpExchange(std::string body)
{
    state.body = std::move(body);
}

// uses-cert: stamp GOLD F513-3B13-4A74-2236
std::size_t FakeHttpExchange::contentLength() const
{
    return state.body.size();
}

// uses-cert: stamp GOLD 3DE8-B45C-491F-ADA0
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

// uses-cert: stamp GOLD ECB9-6CEE-48B4-8A62
std::size_t FakeHttpExchange::bytesRead() const
{
    return state.bytesRead;
}

// uses-cert: stamp GOLD 8874-06BD-2938-42E1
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

// uses-cert: stamp GOLD 0B49-F894-81A7-65E4
boot_shell::EspResult<void> FakeHttpExchange::setContentType(
    boot_shell::ContentType type)
{
    stream.calls.push_back(std::string("type:") +
                           boot_shell::mimeTypeOf(type));
    return {};
}

// uses-cert: stamp GOLD A876-B247-D4DA-357A
boot_shell::EspResult<void> FakeHttpExchange::setHeader(
    boot_shell::HeaderField field)
{
    stream.calls.push_back(std::string("header:") + field.name() + "=" +
                           field.value());
    return {};
}

// uses-cert: stamp GOLD 368F-5BCB-490A-50EC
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

// uses-cert: stamp GOLD D0EE-C7FB-3B4C-C577
boot_shell::EspResult<void> FakeHttpExchange::endChunks()
{
    stream.calls.emplace_back("end");
    return {};
}

// uses-cert: stamp GOLD A82D-D94F-BA37-4264
boot_shell::EspResult<void> FakeEspHttpApi::start(std::uint16_t port)
{
    if (state.faults.start != boot_shell::kEspOk) {
        return std::unexpected(state.faults.start);
    }
    state.listening = true;
    state.port = port;
    return {};
}

// uses-cert: stamp GOLD 4AAC-B1B9-F111-6E40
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

// uses-cert: stamp GOLD 4F84-032B-02BD-473D
boot_shell::EspResult<std::uint16_t> FakeEspHttpApi::requestStatus(
    std::uint16_t port, std::string_view path) const
{
    if (!state.listening || port != state.port) {
        return std::unexpected(boot_shell::kEspErrNotFound);
    }
    FakeHttpExchange exchange{std::string()};
    return deliver(boot::HttpMethod::Get, path, exchange);
}

// uses-cert: stamp GOLD 9B77-ED15-ADB5-0FD5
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
