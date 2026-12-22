// uses-cert: stamp-file GOLD 0B96-8FDF-7E8F-186C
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

// uses-cert: stamp GOLD C44D-8055-C2B3-09CF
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

// uses-cert: stamp GOLD 5A97-F6DD-DD18-186A
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort.value().value())
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] {
            listening_.store(true, std::memory_order_relaxed);
        });
}

// uses-cert: stamp GOLD 885F-2052-A67A-FF58
bool HttpServer::isResponding() const noexcept
{
    return listening_.load(std::memory_order_relaxed) &&
           anyRouteServed();
}

// uses-cert: stamp GOLD 0D5F-45CB-35EB-4243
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

// uses-cert: stamp GOLD 351E-FAD2-2059-DE5C
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || maintenanceRoute_.served() ||
           btRoutes_.served();
}

}  // namespace boot_shell
