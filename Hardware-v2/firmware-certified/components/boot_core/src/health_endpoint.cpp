// uses-cert: stamp-file GOLD 9B26-AA65-08CB-0E3C
/// @file
/// Health endpoint: renders the read-only health report on each GET.

#include "boot/health_endpoint.hpp"

#include <utility>

#include "boot/endpoint_response.hpp"
#include "boot/health_render.hpp"

namespace boot {

// uses-cert: stamp GOLD F181-B941-1493-8C10
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build)
    : source_(source), build_(std::move(build))
{
}

// uses-cert: stamp GOLD 6150-D8D6-A614-C649
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               const IAppIdentitySource& identity)
    : source_(source), build_(std::move(build)), identity_(&identity)
{
}

// uses-cert: stamp GOLD FF58-46FE-3DBA-07A2
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               HealthSections sections)
    : source_(source), build_(std::move(build)), sections_(sections)
{
}

// uses-cert: stamp GOLD 34F0-B601-0E8E-5998
HealthEndpoint::HealthEndpoint(const IHealthSource& source, BuildInfo build,
                               const IAppIdentitySource& identity,
                               HealthSections sections)
    : source_(source),
      build_(std::move(build)),
      identity_(&identity),
      sections_(sections)
{
}

// uses-cert: stamp GOLD 09C5-7FE6-DF11-A58F
HttpResponse HealthEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Get) {
        return notServedResponse();
    }
    return HttpResponse{HttpStatus::Ok, card()};
}

// uses-cert: stamp GOLD E975-A51D-3608-E7B5
std::string HealthEndpoint::card() const
{
    if (identity_ == nullptr) {
        return renderHealth(source_.report(), build_, sections_);
    }
    return renderHealth(source_.report(), build_, identity_->identity(),
                        sections_);
}

}  // namespace boot
