// uses-cert: stamp-file GOLD B167-514C-4D64-9683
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
// uses-cert: stamp GOLD 1FED-A806-46A6-166E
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

    /// Consent to confirm, on POST.
    boot::IEndpoint& confirmConsent;

    /// The Bluetooth commands, on their own paths.
    BtHttpEndpoints bt{};
};

/// Serves the boot routes on the boot port.
// uses-cert: stamp GOLD F8FD-A044-C87D-0982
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
    /// The maintenance route and the consent route, both on POST.
    // uses-cert: stamp GOLD C53F-E4A2-47EB-0B31
    struct SystemRoutes {
        /// Serves the maintenance endpoint on its path.
        EndpointRoute maintenance;

        /// Serves the consent to confirm.
        EndpointRoute consent;
    };

    [[nodiscard]] std::expected<void, boot::BootError> registerRoutes();
    [[nodiscard]] EspResult<void> registerPost(EndpointRoute& route);
    [[nodiscard]] bool anyRouteServed() const noexcept;

    IEspHttpApi& http_;
    EndpointRoute healthRoute_;
    EndpointRoute recoveryRoute_;
    UploadRoute uploadRoute_;
    SystemRoutes system_;
    BtRoutes btRoutes_;
    /// Written by the starting task, read by the server and confirm tasks.
    /// Relaxed: a reader that sees it uses only the atomic flags of the
    /// routes, built before any of those tasks asks.
    std::atomic<bool> listening_ = false;
};

}  // namespace boot_shell
