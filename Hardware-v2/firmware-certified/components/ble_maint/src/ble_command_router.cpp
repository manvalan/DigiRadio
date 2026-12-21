// uses-cert: stamp-file GOLD 56E4-EA58-B810-7DEA
/// @file
/// Command router: the filter first, then the endpoint of the command.

#include "ble_maint/ble_command_router.hpp"

#include <string>

#include "ble_maint/router_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// An answer with a status and an error code.
// uses-cert: stamp GOLD 846F-E801-A47A-3969
boot::HttpResponse refusal(boot::HttpStatus status, const char* code)
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonErrorField, code);
    return boot::HttpResponse{status, json.str()};
}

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

// uses-cert: stamp GOLD D6CC-C375-6EE8-EA47
boot::HttpResponse BleCommandRouter::run(commands::CommandId id,
                                         std::string_view body)
{
    if (filter_.check(id) != commands::Verdict::Allowed) {
        return refusal(boot::HttpStatus::Forbidden, kErrorCommandDenied);
    }
    return dispatch(id, body);
}

// uses-cert: stamp GOLD 03AD-AB2A-0A99-E3CE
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
        return refusal(boot::HttpStatus::NotFound, kErrorNotAvailable);
    }
}

}  // namespace ble_maint
