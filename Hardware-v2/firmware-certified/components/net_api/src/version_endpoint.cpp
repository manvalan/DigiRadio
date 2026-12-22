// uses-cert: stamp-file GOLD 04A6-E8A0-F3D7-952C
/// @file
/// The version route: gate, two port reads, answer.

#include "api/version_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/route_features.hpp"
#include "api/version_codec.hpp"

namespace api {

// uses-cert: stamp GOLD F5C2-7E05-B171-10CB
boot::HttpResponse VersionEndpoint::handle(const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::Status};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto image = ports_.image.current();
    if (!image) {
        return portFailureResponse(PortDomain::System, image.error());
    }
    const auto address = ports_.station.address();
    if (!address) {
        return portFailureResponse(PortDomain::System, address.error());
    }
    return okResponse(
        serializeVersion(*image, *address, featuresOf(kRouteGroups)));
}

}  // namespace api
