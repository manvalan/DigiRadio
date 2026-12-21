// uses-cert: stamp-file GOLD 4721-CB98-7665-82F6
/// @file
/// Wi-Fi settings endpoint: parse, store, answer without the values.

#include "ble_maint/wifi_set_endpoint.hpp"

#include "ble_maint/error_response.hpp"
#include "ble_maint/password_endpoint_constants.hpp"
#include "ble_maint/router_constants.hpp"
#include "ble_maint/wifi_set_request.hpp"
#include "boot/endpoint_response.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// The answer to a request that was refused.
// uses-cert: stamp GOLD 6964-474A-5AFE-A5A2
boot::HttpResponse refusalOf(const WifiSetFailure& refusal)
{
    const bool rejected = refusal.error == WifiSetError::Rejected;
    return errorResponse(boot::HttpStatus::BadRequest,
                         rejected ? kErrorWifiInvalid : kErrorBadRequest);
}

/// The answer to a request that was stored.
// uses-cert: stamp GOLD A0CF-AB04-80FC-6E9D
boot::HttpResponse storedResponse()
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonStatusField, kStatusStored);
    return boot::HttpResponse{boot::HttpStatus::Ok, json.str()};
}

}  // namespace

// uses-cert: stamp GOLD 91DF-9A88-2058-4ECB
WifiSetEndpoint::WifiSetEndpoint(boot::IWifiCredentialSink& sink) noexcept
    : sink_(sink)
{
}

// uses-cert: stamp GOLD B064-E3CF-D9A8-1E69
boot::HttpResponse WifiSetEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Post) {
        return boot::notServedResponse();
    }
    const auto credentials = parseWifiSet(request.body);
    if (!credentials) {
        return refusalOf(credentials.error());
    }
    if (!sink_.save(*credentials)) {
        return errorResponse(boot::HttpStatus::InternalError, kErrorStoreWrite);
    }
    return storedResponse();
}

}  // namespace ble_maint
