// uses-cert: stamp-file GOLD C1F0-F396-C2B5-8DF1
/// @file
/// Health endpoint: renders the read-only health report on each GET.

#include "boot/health_endpoint.hpp"

#include <utility>

#include "boot/endpoint_response.hpp"
#include "boot/health_render.hpp"

namespace boot {

// uses-cert: stamp GOLD A565-0594-1507-4D82
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build)
    : source_(source), build_(std::move(build))
{
}

// uses-cert: stamp GOLD 34CD-F2E3-16E1-7B29
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               const IAppIdentitySource& identity)
    : source_(source), build_(std::move(build)), identity_(&identity)
{
}

// uses-cert: stamp GOLD 718B-A1DF-EFB9-71E9
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               HealthSections sections)
    : source_(source), build_(std::move(build)), sections_(sections)
{
}

// uses-cert: stamp GOLD F665-7B4D-B32C-5DD1
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               const IAppIdentitySource& identity,
                               HealthSections sections)
    : source_(source),
      build_(std::move(build)),
      identity_(&identity),
      sections_(sections)
{
}

// uses-cert: stamp GOLD 3081-41EE-FD9E-FDAC
HttpResponse HealthEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Get) {
        return notServedResponse();
    }
    return HttpResponse{HttpStatus::Ok, card()};
}

// uses-cert: stamp GOLD 33C4-50E0-8577-1AF2
std::string HealthEndpoint::card() const
{
    if (identity_ == nullptr) {
        return renderHealth(source_.report(), build_, sections_);
    }
    return renderHealth(source_.report(), build_, identity_->identity(),
                        sections_);
}

}  // namespace boot
