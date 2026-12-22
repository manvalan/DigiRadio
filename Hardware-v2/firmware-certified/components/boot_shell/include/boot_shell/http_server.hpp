// uses-cert: stamp-file GOLD 6918-3202-10A5-D6D9
/// @file
/// The HTTP server of the boot path: the boot routes, and the rule for
/// when the server counts as responding.
#pragma once

#include <atomic>
#include <expected>
#include <string_view>

#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_listener.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/bt_routes.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/upload_route.hpp"

namespace boot_shell {

/// The endpoints the server routes to, passed as one object.
// uses-cert: stamp GOLD 80D8-7535-869D-22E8
struct ServerEndpoints {
    /// Read-only health endpoint, on GET.
    boot::IEndpoint& health;

    /// Recovery endpoint, on POST.
    boot::IEndpoint& recovery;

    /// Firmware upload, on POST.
    boot::OtaEndpoint& upload;

    /// Maintenance endpoint, on POST at the path below.
    boot::IEndpoint& maintenance;

    /// Path of the maintenance route.
    std::string_view maintenancePath;

    /// The Bluetooth commands, on their own paths.
    BtHttpEndpoints bt{};
};

/// Serves the health, upload and recovery routes on the boot port.
// uses-cert: stamp GOLD FC91-7E7D-8CB9-87B8
class HttpServer final : public boot::IHttpListener {
public:
    /// Serves the endpoints through the HTTP seam, which must outlive the
    /// server.
    HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept;

    /// Starts listening and registers the routes.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

    /// True while listening and after at least one request was answered.
    [[nodiscard]] bool isResponding() const noexcept;

private:
    [[nodiscard]] std::expected<void, boot::BootError> registerRoutes();
    [[nodiscard]] bool anyRouteServed() const noexcept;

    IEspHttpApi& http_;
    EndpointRoute healthRoute_;
    EndpointRoute recoveryRoute_;
    UploadRoute uploadRoute_;
    EndpointRoute maintenanceRoute_;
    BtRoutes btRoutes_;
    /// Written by the starting task, read by the server and confirm tasks.
    /// Relaxed: a reader that sees it uses only the atomic flags of the
    /// routes, built before any of those tasks asks.
    std::atomic<bool> listening_ = false;
};

}  // namespace boot_shell
