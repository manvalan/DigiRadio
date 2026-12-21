// uses-cert: stamp-file GOLD 62BF-A4F0-DC9C-5340
/// @file
/// HTTP server of the boot path: listen, then register the routes.

#include "boot_shell/http_server.hpp"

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

// uses-cert: stamp GOLD 8101-DC44-7030-F435
HttpServer::HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept
    : http_(http),
      healthRoute_(endpoints.health, boot::HttpMethod::Get, boot::kHealthPath),
      recoveryRoute_(endpoints.recovery, boot::HttpMethod::Post,
                     boot::kRecoveryPath),
      uploadRoute_(endpoints.upload),
      maintenanceRoute_(endpoints.maintenance, boot::HttpMethod::Post,
                        endpoints.maintenancePath),
      btRoutes_(endpoints.bt)
{
}

// uses-cert: stamp GOLD E681-773D-4CAA-3A61
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort)
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] { listening_ = true; });
}

// uses-cert: stamp GOLD F6C8-1B34-8138-FFD6
bool HttpServer::isResponding() const noexcept
{
    return listening_ && anyRouteServed();
}

// uses-cert: stamp GOLD AC5D-A704-2C91-4B80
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
        .and_then([this] {
            return http_.registerRoute(maintenanceRoute_.path(),
                                       boot::HttpMethod::Post,
                                       maintenanceRoute_);
        })
        .and_then([this] { return btRoutes_.registerOn(http_); })
        .transform_error(listenFailed);
}

// uses-cert: stamp GOLD C84E-C4AD-3F7A-7BE8
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || maintenanceRoute_.served() ||
           btRoutes_.served();
}

}  // namespace boot_shell
