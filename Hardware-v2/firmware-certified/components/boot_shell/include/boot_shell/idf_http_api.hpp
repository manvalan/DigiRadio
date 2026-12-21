// uses-cert: stamp-file GOLD 2626-1225-9E2E-4F89
/// @file
/// ESP-IDF implementation of the HTTP server seam. Compiled for the target
/// only.
#pragma once

#include <cstdint>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_api.hpp"

namespace boot_shell {

/// Starts the ESP-IDF HTTP server and registers its routes.
// uses-cert: stamp GOLD E1C9-B632-EECC-96F5
class IdfHttpApi final : public IEspHttpApi {
public:
    /// Starts the server on the port.
    [[nodiscard]] EspResult<void> start(std::uint16_t port) override;

    /// Registers the route. The path must have static storage, because the
    /// server keeps the pointer; the handler must outlive the server.
    [[nodiscard]] EspResult<void> registerRoute(
        std::string_view path, boot::HttpMethod method,
        IEspHttpHandler& handler) override;

    /// Loopback GET of the path on the port; returns the status answered.
    [[nodiscard]] EspResult<std::uint16_t> requestStatus(
        std::uint16_t port, std::string_view path) const override;

private:
    void* server_ = nullptr;
};

}  // namespace boot_shell
