// uses-cert: stamp-file GOLD 010A-5786-5E23-E759
/// @file
/// HTTP server of the boot path: listen, then register the three routes.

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

// uses-cert: stamp GOLD FE32-0463-119B-66B1
HttpServer::HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept
    : http_(http),
      healthRoute_(endpoints.health, boot::HttpMethod::Get, boot::kHealthPath),
      recoveryRoute_(endpoints.recovery, boot::HttpMethod::Post,
                     boot::kRecoveryPath),
      uploadRoute_(endpoints.upload)
{
}

// uses-cert: stamp GOLD 0616-924D-75CF-C124
std::expected<void, boot::BootError> HttpServer::start()
{
    return http_.start(boot::kHttpPort)
        .transform_error(listenFailed)
        .and_then([this] { return registerRoutes(); })
        .transform([this] { listening_ = true; });
}

// uses-cert: stamp GOLD 6080-C8A5-87C6-01BF
bool HttpServer::isResponding() const noexcept
{
    return listening_ && anyRouteServed();
}

// uses-cert: stamp GOLD 2B1D-BD23-1412-2ED7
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
        .transform_error(listenFailed);
}

// uses-cert: stamp GOLD EDFD-8BD8-1C94-6EDF
bool HttpServer::anyRouteServed() const noexcept
{
    return healthRoute_.served() || recoveryRoute_.served() ||
           uploadRoute_.served();
}

}  // namespace boot_shell
