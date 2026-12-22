// uses-cert: stamp-file GOLD B30E-5E05-E469-2484
/// @file
/// HTTP server of the boot path: listen, then register the four routes.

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

// uses-cert: stamp GOLD F21A-D2DF-CAE5-644C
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

// uses-cert: stamp GOLD DE13-707A-D826-4B20
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort.value().value())
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] {
            listening_.store(true, std::memory_order_relaxed);
        });
}

// uses-cert: stamp GOLD EB34-25F3-EFD5-A08F
bool HttpServer::isResponding() const noexcept
{
    return listening_.load(std::memory_order_relaxed) &&
           anyRouteServed();
}

// uses-cert: stamp GOLD 0B81-ACED-2C3F-4EAC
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

// uses-cert: stamp GOLD 14A3-9B2F-527F-4947
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || maintenanceRoute_.served();
}

}  // namespace boot_shell
