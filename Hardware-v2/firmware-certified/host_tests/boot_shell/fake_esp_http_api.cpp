// uses-cert: stamp-file GOLD 62D8-8229-145E-8DB2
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

namespace boot_shell_test {

// uses-cert: stamp GOLD 4C07-99A8-3A1D-245F
FakeHttpExchange::FakeHttpExchange(std::string body)
{
    state.body = std::move(body);
}

// uses-cert: stamp GOLD 94E4-B059-991C-0DDA
std::size_t FakeHttpExchange::contentLength() const
{
    return state.body.size();
}

// uses-cert: stamp GOLD 7188-D5F2-9C07-1C5E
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

// uses-cert: stamp GOLD 60F7-CC75-3A6E-E68E
std::size_t FakeHttpExchange::bytesRead() const
{
    return state.bytesRead;
}

// uses-cert: stamp GOLD C1E9-EBE6-8220-7C1B
boot_shell::EspResult<void> FakeHttpExchange::reply(boot::HttpStatus status,
                                                    std::string_view body)
{
    if (state.replyFault != boot_shell::kEspOk) {
        return std::unexpected(state.replyFault);
    }
    state.replyStatus = static_cast<std::uint16_t>(status);
    state.replyBody = std::string(body);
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
