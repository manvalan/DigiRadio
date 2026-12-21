// uses-cert: stamp-file GOLD A611-EFC3-0621-2CF2
/// @file
/// Health endpoint: renders the read-only health report on each GET.

#include "boot/health_endpoint.hpp"

#include <utility>

#include "boot/endpoint_response.hpp"
#include "boot/health_render.hpp"

namespace boot {

// uses-cert: stamp GOLD 7ABE-B00B-427D-D87B
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build)
    : source_(source), build_(std::move(build))
{
}

// uses-cert: stamp GOLD CCB0-6080-D6C5-1576
HttpResponse HealthEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Get) {
        return notServedResponse();
    }
    return HttpResponse{HttpStatus::Ok,
                        renderHealth(source_.report(), build_)};
}

}  // namespace boot
