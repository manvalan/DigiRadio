// uses-cert: stamp-file GOLD D662-243D-A58B-5340
/// @file
/// HTTP server of the boot path: listen, then register the five routes.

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

// uses-cert: stamp GOLD D90C-609B-A35C-AC19
HttpServer::HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept
    : http_(http),
      healthRoute_(endpoints.health, boot::HttpMethod::Get, boot::kHealthPath),
      recoveryRoute_(endpoints.recovery, boot::HttpMethod::Post,
                     boot::kRecoveryPath),
      uploadRoute_(endpoints.upload),
      maintenanceRoute_(endpoints.maintenance, boot::HttpMethod::Post,
                        endpoints.maintenancePath),
      consentRoute_(endpoints.confirmConsent, boot::HttpMethod::Post,
                    boot::kConfirmConsentPath)
{
}

// uses-cert: stamp GOLD 4688-829C-19C6-1C2B
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort.value().value())
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] {
            listening_.store(true, std::memory_order_relaxed);
        });
}

// uses-cert: stamp GOLD 106E-66A9-BEE7-B22C
bool HttpServer::isResponding() const noexcept
{
    return listening_.load(std::memory_order_relaxed) &&
           anyRouteServed();
}

// uses-cert: stamp GOLD 6E6B-077A-7EFC-4A08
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
        .and_then([this] {
            return http_.registerRoute(consentRoute_.path(),
                                       boot::HttpMethod::Post, consentRoute_);
        })
        .transform_error(listenFailed);
}

// uses-cert: stamp GOLD E2F2-8B32-43AF-04D4
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served() || maintenanceRoute_.served() ||
           consentRoute_.served();
}

}  // namespace boot_shell
