// uses-cert: stamp-file GOLD 2440-9639-C548-B812
/// @file
/// Health endpoint: renders the read-only health report on each GET.

#include "boot/health_endpoint.hpp"

#include <utility>

#include "boot/endpoint_response.hpp"
#include "boot/health_render.hpp"

namespace boot {

// uses-cert: stamp GOLD 7AC6-AA48-057F-3830
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build)
    : source_(source), build_(std::move(build))
{
}

// uses-cert: stamp GOLD E874-4FAB-BD40-5F62
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               const IAppIdentitySource& identity)
    : source_(source), build_(std::move(build)), identity_(&identity)
{
}

// uses-cert: stamp GOLD 1607-9A64-2FAD-A88E
HttpResponse HealthEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Get) {
        return notServedResponse();
    }
    return HttpResponse{HttpStatus::Ok, card()};
}

// uses-cert: stamp GOLD BB2D-4A8C-2941-CDEC
std::string HealthEndpoint::card() const
{
    if (identity_ == nullptr) {
        return renderHealth(source_.report(), build_);
    }
    return renderHealth(source_.report(), build_, identity_->identity());
}

}  // namespace boot
