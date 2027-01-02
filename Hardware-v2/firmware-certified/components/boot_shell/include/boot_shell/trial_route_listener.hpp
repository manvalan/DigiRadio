// uses-cert: stamp-file GOLD 5C12-8342-8BAC-FEC3
/// @file
/// Listener of the trial image: the boot server, then one more route.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <string_view>

#include "boot/boot_error.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_listener.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/esp_http_api.hpp"

namespace boot_shell {

/// What the listener serves, passed as one object. Every member must
/// outlive the listener.
// uses-cert: stamp GOLD 1224-65B5-9FD6-3A1D
struct TrialRouteParts {
    /// The boot server, started first.
    boot::IHttpListener& server;
    /// The HTTP seam the server listens through.
    IEspHttpApi& http;
    /// The endpoint of the trial route, on GET and PUT.
    boot::IEndpoint& endpoint;
    /// Its path, which must outlive the listener.
    std::string_view path;
};

/// Starts the boot server, then serves the trial endpoint on GET and PUT.
/// A route that was refused is asked again at the next start, the ones
/// already served are not. Built only in the trial image.
// uses-cert: stamp GOLD D8B5-5D91-D871-EF7D
class TrialRouteListener final : public boot::IHttpListener {
public:
    /// Serves the given parts.
    explicit TrialRouteListener(const TrialRouteParts& parts);

    /// Starts the server, then registers the routes not served yet.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

private:
    [[nodiscard]] std::expected<void, boot::BootError> registerRoutes();

    boot::IHttpListener& server_;
    IEspHttpApi& http_;
    std::array<EndpointRoute, 2> routes_;
    std::size_t registered_ = 0;
};

}  // namespace boot_shell
