// uses-cert: stamp-file GOLD 880B-549C-47D7-A4EB
/// @file
/// Compact status endpoint: renders the compact status on each GET.

#include "ble_maint/compact_status_endpoint.hpp"

#include <utility>

#include "ble_maint/compact_status.hpp"
#include "boot/endpoint_response.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD E317-833A-D62E-326D
CompactStatusEndpoint::CompactStatusEndpoint(
    const boot::IHealthSource& source, boot::BuildInfo build,
    const boot::SafeReturnStatusCell& safeReturn)
    : source_(source), build_(std::move(build)), safeReturn_(safeReturn)
{
}

// uses-cert: stamp GOLD 0C69-8DC4-8626-260F
boot::HttpResponse CompactStatusEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Get) {
        return boot::notServedResponse();
    }
    return boot::HttpResponse{
        boot::HttpStatus::Ok,
        renderCompactStatus(source_.report(),
                            CompactExtras{build_.firmware, {},
                                          safeReturn_.get()})};
}

}  // namespace ble_maint
