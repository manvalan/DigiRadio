// uses-cert: stamp-file GOLD B410-3B36-2523-83B0
/// @file
/// Listener of the trial image: the server first, then the trial routes.

#include "boot_shell/trial_route_listener.hpp"

#include "boot/http_types.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// Methods of the routes, in the order of the routes.
constexpr std::array<boot::HttpMethod, 2> kMethods{boot::HttpMethod::Get,
                                                  boot::HttpMethod::Put};

}  // namespace

// uses-cert: stamp GOLD 11A6-29FF-DFD4-C9AE
TrialRouteListener::TrialRouteListener(const TrialRouteParts& parts)
    : server_(parts.server),
      http_(parts.http),
      routes_{EndpointRoute{parts.endpoint, kMethods[0], parts.path},
              EndpointRoute{parts.endpoint, kMethods[1], parts.path}}
{
}

// uses-cert: stamp GOLD 4879-8EA4-0C39-5097
std::expected<void, boot::BootError> TrialRouteListener::start()
{
    return server_.start().and_then([this] { return registerRoutes(); });
}

/// A refused route stops here; the next start resumes at it.
// uses-cert: stamp GOLD 04BB-0BE3-02A8-5613
std::expected<void, boot::BootError> TrialRouteListener::registerRoutes()
{
    while (registered_ < routes_.size()) {
        EndpointRoute& route = routes_[registered_];
        if (!http_.registerRoute(route.path(), kMethods[registered_], route)) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
        ++registered_;
    }
    return {};
}

}  // namespace boot_shell
