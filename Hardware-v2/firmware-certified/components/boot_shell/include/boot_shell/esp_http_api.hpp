// uses-cert: stamp-file GOLD E343-B138-75C2-7E5E
/// @file
/// Seam over the ESP-IDF HTTP server and its loopback client calls.
#pragma once

#include <cstdint>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The HTTP server of the board. The handlers it is given must outlive it.
// uses-cert: stamp GOLD 980D-062E-F0BD-6CD4
class IEspHttpApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspHttpApi() = default;

    /// Starts the server listening on the given TCP port.
    [[nodiscard]] virtual EspResult<void> start(std::uint16_t port) = 0;

    /// Routes requests with the path and method to the handler.
    [[nodiscard]] virtual EspResult<void> registerRoute(
        std::string_view path, boot::HttpMethod method,
        IEspHttpHandler& handler) = 0;

    /// Sends a GET to the server on the port and returns the status code of
    /// the answer. The request is a loopback probe of the server itself.
    [[nodiscard]] virtual EspResult<std::uint16_t> requestStatus(
        std::uint16_t port, std::string_view path) const = 0;
};

}  // namespace boot_shell
