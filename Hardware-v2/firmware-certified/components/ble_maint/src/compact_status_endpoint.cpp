// uses-cert: stamp-file GOLD 2EFD-A9C9-6AAC-FF16
/// @file
/// Compact status endpoint: renders the compact status on each GET.

#include "ble_maint/compact_status_endpoint.hpp"

#include <utility>

#include "ble_maint/compact_status.hpp"
#include "boot/endpoint_response.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 757F-3139-0832-5EE9
CompactStatusEndpoint::CompactStatusEndpoint(
    const boot::IHealthSource& source, boot::BuildInfo build)
    : source_(source), build_(std::move(build))
{
}

// uses-cert: stamp GOLD A635-DB05-1955-BA12
boot::HttpResponse CompactStatusEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Get) {
        return boot::notServedResponse();
    }
    return boot::HttpResponse{
        boot::HttpStatus::Ok,
        renderCompactStatus(source_.report(),
                            CompactExtras{build_.firmware})};
}

}  // namespace ble_maint
