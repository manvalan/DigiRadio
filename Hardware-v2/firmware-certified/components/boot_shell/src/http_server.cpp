// uses-cert: stamp-file GOLD 5D01-3D4E-59A3-F026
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
// uses-cert: stamp GOLD 16C7-B815-8E4B-6C2B
boot::BootError listenFailed(EspCode code) noexcept
{
    static_cast<void>(code);
    return boot::BootError::ListenFailed;
}

}  // namespace

// uses-cert: stamp GOLD B57E-49E8-2F29-CD4B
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

// uses-cert: stamp GOLD 16CF-ED75-B452-7E99
std::expected<void, boot::BootError> HttpServer::start()
{
    http_.rewind();
    return http_.start(boot::kHttpPort.value().value())
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] {
            listening_.store(true, std::memory_order_relaxed);
        });
}

// uses-cert: stamp GOLD 9C48-DEC7-1619-2584
bool HttpServer::isResponding() const noexcept
{
    return listening_.load(std::memory_order_relaxed) &&
           anyRouteServed();
}

// uses-cert: stamp GOLD B107-415B-3C35-E118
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

// uses-cert: stamp GOLD F352-17D1-9135-0316
EspResult<void> HttpServer::registerPost(EndpointRoute& route)
{
    return http_.registerRoute(route.path(), boot::HttpMethod::Post, route);
}

// uses-cert: stamp GOLD A368-6220-0463-94B2
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || system_.maintenance.served() ||
           system_.consent.served() || btRoutes_.served();
}

}  // namespace boot_shell
