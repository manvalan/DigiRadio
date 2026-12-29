// uses-cert: stamp-file GOLD B20A-DC25-03CC-883A
/// @file
/// ESP-IDF forwarders of the HTTP server seam: start, register, loopback GET.

#include "boot_shell/idf_http_api.hpp"

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/http_method_map.hpp"
#include "boot_shell/http_session_budget.hpp"
#include "boot_shell/http_session_policy.hpp"
#include "boot_shell/idf_http_exchange.hpp"
#include "boot_shell/shell_constants.hpp"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "sdkconfig.h"

namespace boot_shell {

// The sessions, the server's own sockets and the free ones for the clients
// of the device must fit in lwIP: past it httpd_start refuses the settings,
// and below it the site download finds no socket.
static_assert(kHttpSocketBudget <= CONFIG_LWIP_MAX_SOCKETS,
              "CONFIG_LWIP_MAX_SOCKETS is too small for the HTTP sessions");

namespace {

/// Runs the handler of a route for one request the ESP-IDF server received.
// uses-cert: stamp GOLD 8DB7-1F81-4A5E-4B2A
esp_err_t dispatchRequest(httpd_req_t* request)
{
    auto* handler = static_cast<IEspHttpHandler*>(request->user_ctx);
    IdfHttpExchange exchange(request);
    handler->onRequest(exchange);
    return ESP_OK;
}

/// Address of the path on the loopback host and port.
// uses-cert: stamp GOLD A843-B6ED-8291-075D
std::string loopbackUrl(std::uint16_t port, std::string_view path)
{
    return std::string("http://") + kLoopbackHost + ":" +
           std::to_string(port) + std::string(path);
}

}  // namespace

// uses-cert: stamp GOLD 9587-563E-EBF7-60C1
EspResult<void> IdfHttpApi::start(std::uint16_t port)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = port;
    config.stack_size = kHttpServerStackBytes;
    config.max_uri_handlers = kMaxUriHandlers;
    applySessionPolicy(kHttpSessionPolicy, config);
    return statusOf(httpd_start(&server_, &config));
}

// uses-cert: stamp GOLD D849-D246-75D8-24D5
EspResult<void> IdfHttpApi::registerRoute(std::string_view path,
                                          boot::HttpMethod method,
                                          IEspHttpHandler& handler)
{
    httpd_uri_t uri{};
    uri.uri = path.data();
    uri.method = methodValue<httpd_method_t>(
        method, {HTTP_GET, HTTP_POST, HTTP_PUT, HTTP_DELETE});
    uri.handler = dispatchRequest;
    uri.user_ctx = &handler;
    return statusOf(httpd_register_uri_handler(server_, &uri));
}

// uses-cert: stamp GOLD 01A6-DDC2-D97C-7ACD
EspResult<std::uint16_t> IdfHttpApi::requestStatus(std::uint16_t port,
                                                   std::string_view path) const
{
    const std::string url = loopbackUrl(port, path);
    esp_http_client_config_t config{};
    config.url = url.c_str();
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) {
        return std::unexpected(kEspFail);
    }
    const EspCode result = esp_http_client_perform(client);
    const int status = esp_http_client_get_status_code(client);
    static_cast<void>(esp_http_client_cleanup(client));
    if (result != kEspOk) {
        return std::unexpected(result);
    }
    return static_cast<std::uint16_t>(status);
}

}  // namespace boot_shell
