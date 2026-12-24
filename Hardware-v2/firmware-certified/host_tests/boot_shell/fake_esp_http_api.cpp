// uses-cert: stamp-file GOLD 08DC-D43D-E5F6-C8B5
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

// uses-cert: stamp GOLD B706-272F-3B1A-6749
FakeHttpExchange::FakeHttpExchange(std::string body)
{
    state.body = std::move(body);
}

// uses-cert: stamp GOLD 1933-7918-DE17-0F3B
std::size_t FakeHttpExchange::contentLength() const
{
    return state.body.size();
}

// uses-cert: stamp GOLD EE4E-55C2-F764-3976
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

// uses-cert: stamp GOLD 5FCC-9357-0A90-623F
std::size_t FakeHttpExchange::bytesRead() const
{
    return state.bytesRead;
}

// uses-cert: stamp GOLD 8367-B1B2-5FB8-F3C5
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

// uses-cert: stamp GOLD DBC9-B891-D875-0A93
boot_shell::EspResult<void> FakeHttpExchange::setContentType(
    boot_shell::ContentType type)
{
    stream.calls.push_back(std::string("type:") +
                           boot_shell::mimeTypeOf(type));
    return {};
}

// uses-cert: stamp GOLD 060F-3F18-900C-9A6F
boot_shell::EspResult<void> FakeHttpExchange::setHeader(
    boot_shell::HeaderField field)
{
    stream.calls.push_back(std::string("header:") + field.name() + "=" +
                           field.value());
    return {};
}

// uses-cert: stamp GOLD FF15-370A-2DCE-AFF2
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

// uses-cert: stamp GOLD F097-A39F-81E5-E140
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
