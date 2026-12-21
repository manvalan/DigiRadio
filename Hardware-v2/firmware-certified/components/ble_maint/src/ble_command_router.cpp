// uses-cert: stamp-file GOLD A488-F910-57F9-F6A7
/// @file
/// Command router: the filter first, then the endpoint of the command.

#include "ble_maint/ble_command_router.hpp"

#include <string>

#include "ble_maint/error_response.hpp"
#include "ble_maint/router_constants.hpp"

namespace ble_maint {

namespace {

/// The request that an endpoint gets: a method, no path, the body.
// uses-cert: stamp GOLD F3EF-4ACA-2D40-3180
boot::HttpRequest requestOf(boot::HttpMethod method, std::string_view body)
{
    return boot::HttpRequest{method, {}, std::string(body)};
}

}  // namespace

// uses-cert: stamp GOLD 2D91-C76B-78CA-8994
BleCommandRouter::BleCommandRouter(const BleEndpoints& endpoints) noexcept
    : endpoints_(endpoints)
{
}

// uses-cert: stamp GOLD 62CB-28CE-C3D7-CDC6
boot::HttpResponse BleCommandRouter::run(commands::CommandId id,
                                         std::string_view body)
{
    if (filter_.check(id) != commands::Verdict::Allowed) {
        return errorResponse(boot::HttpStatus::Forbidden, kErrorCommandDenied);
    }
    return dispatch(id, body);
}

// uses-cert: stamp GOLD 2976-814D-5885-E3DD
boot::HttpResponse BleCommandRouter::dispatch(commands::CommandId id,
                                              std::string_view body)
{
    switch (id) {
    case commands::CommandId::Status:
        return endpoints_.status.handle(
            requestOf(boot::HttpMethod::Get, body));
    case commands::CommandId::WifiSet:
        return endpoints_.wifiSet.handle(
            requestOf(boot::HttpMethod::Post, body));
    case commands::CommandId::SafeRestart:
        return endpoints_.safeRestart.handle(
            requestOf(boot::HttpMethod::Post, body));
    default:
        return errorResponse(boot::HttpStatus::NotFound, kErrorNotAvailable);
    }
}

}  // namespace ble_maint
