// uses-cert: stamp-file GOLD 2146-02E9-875E-480E
/// @file
/// The HTTP server of the boot path: the three boot routes, and the rule for
/// when the server counts as responding.
#pragma once

#include <expected>
#include <string_view>

#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_listener.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/upload_route.hpp"

namespace boot_shell {

/// The endpoints the server routes to, passed as one object.
// uses-cert: stamp GOLD 5A67-5263-0799-A0B6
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
};

/// Serves the health, upload and recovery routes on the boot port.
// uses-cert: stamp GOLD CBB6-BCD9-1B97-2D5C
class HttpServer final : public boot::IHttpListener {
public:
    /// Serves the endpoints through the HTTP seam, which must outlive the
    /// server.
    HttpServer(IEspHttpApi& http, ServerEndpoints endpoints) noexcept;

    /// Starts listening and registers the four routes.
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
    std::string_view maintenancePath_;
    bool listening_ = false;
};

}  // namespace boot_shell
