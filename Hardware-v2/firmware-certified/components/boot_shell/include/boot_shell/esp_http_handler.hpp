// uses-cert: stamp-file GOLD 59D8-F511-BB6E-B753
/// @file
/// Receiver of the requests of one route of the ESP-IDF HTTP server.
#pragma once

#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

/// Serves the requests that arrive on one path and method. The server calls
/// it on its own task; the handler must outlive the route.
// uses-cert: stamp GOLD 3291-478E-FBE8-2704
class IEspHttpHandler {
public:
    /// Lets the concrete handler release its resources.
    virtual ~IEspHttpHandler() = default;

    /// Serves one request and sends its answer through the exchange.
    virtual void onRequest(IEspHttpExchange& exchange) = 0;
};

}  // namespace boot_shell
