// uses-cert: stamp-file GOLD C2E0-266A-52B0-63A2
/// @file
/// HTTP server of the boot path: listen, then register the four routes.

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

// uses-cert: stamp GOLD FDC7-AB83-70A8-9335
HttpServer::HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept
    : http_(http),
      healthRoute_(endpoints.health, boot::HttpMethod::Get, boot::kHealthPath),
      recoveryRoute_(endpoints.recovery, boot::HttpMethod::Post,
                     boot::kRecoveryPath),
      uploadRoute_(endpoints.upload),
      maintenanceRoute_(endpoints.maintenance, boot::HttpMethod::Post,
                        endpoints.maintenancePath),
      maintenancePath_(endpoints.maintenancePath)
{
}

// uses-cert: stamp GOLD C94F-61DC-513D-B97D
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort)
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] { listening_ = true; });
}

// uses-cert: stamp GOLD FCD9-E52F-0E51-B420
bool HttpServer::isResponding() const noexcept
{
    return listening_ && anyRouteServed();
}

// uses-cert: stamp GOLD 84C1-63A1-669D-F4A9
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
            return http_.registerRoute(maintenancePath_,
                                       boot::HttpMethod::Post,
                                       maintenanceRoute_);
        })
        .transform_error(listenFailed);
}

// uses-cert: stamp GOLD E1AC-CE33-865B-3298
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || maintenanceRoute_.served();
}

}  // namespace boot_shell
