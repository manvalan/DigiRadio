// uses-cert: stamp-file GOLD 7EA9-243E-D9C3-BA30
/// @file
/// HTTP server of the boot path: listen, then register the routes.

#include "boot_shell/http_server.hpp"

#include <atomic>
#include <expected>

#include "boot/boot_error.hpp"
#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// Error every failed call of the start turns into.
// uses-cert: stamp GOLD F07E-2159-1201-BF21
boot::BootError listenFailed(EspCode code) noexcept
{
    static_cast<void>(code);
    return boot::BootError::ListenFailed;
}

}  // namespace

// uses-cert: stamp GOLD 0EE4-70FF-EA1E-0CDA
HttpServer::HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept
    : http_(http),
      healthRoute_(endpoints.health, boot::HttpMethod::Get, boot::kHealthPath),
      recoveryRoute_(endpoints.recovery, boot::HttpMethod::Post,
                     boot::kRecoveryPath),
      uploadRoute_(endpoints.upload),
      system_{{endpoints.maintenance, boot::HttpMethod::Post,
               endpoints.maintenancePath},
              {endpoints.confirmConsent, boot::HttpMethod::Post,
               boot::kConfirmConsentPath}},
      btRoutes_(endpoints.bt)
{
}

// uses-cert: stamp GOLD 71E6-4EE6-5A3F-1D21
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort.value().value())
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] {
            listening_.store(true, std::memory_order_relaxed);
        });
}

// uses-cert: stamp GOLD 7B1D-DD13-F29A-255E
bool HttpServer::isResponding() const noexcept
{
    return listening_.load(std::memory_order_relaxed) &&
           anyRouteServed();
}

// uses-cert: stamp GOLD 5B06-268C-5A6D-FA4F
std::expected<void, boot::BootError> HttpServer::registerRoutes()
{
    return http_
        .registerRoute(boot::kHealthPath, boot::HttpMethod::Get, healthRoute_)
        .and_then([this] {
            return http_.registerRoute(boot::kOtaPath, boot::HttpMethod::Post,
                                       uploadRoute_);
        })
        .and_then([this] {
            return http_.registerRoute(boot::kRecoveryPath,
                                       boot::HttpMethod::Post, recoveryRoute_);
        })
        .and_then([this] { return registerPost(system_.maintenance); })
        .and_then([this] { return registerPost(system_.consent); })
        .and_then([this] { return btRoutes_.registerOn(http_); })
        .transform_error(listenFailed);
}

// uses-cert: stamp GOLD 1A18-E6E6-6952-F6D4
EspResult<void> HttpServer::registerPost(EndpointRoute& route)
{
    return http_.registerRoute(route.path(), boot::HttpMethod::Post, route);
}

// uses-cert: stamp GOLD EE45-7D84-4F94-B7E7
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || system_.maintenance.served() ||
           system_.consent.served() || btRoutes_.served();
}

}  // namespace boot_shell
