// uses-cert: stamp-file GOLD D67D-32DA-CA42-255E
/// @file
/// The Wi-Fi routes: gate, one port call, answer.

#include "api/wifi_endpoints.hpp"

#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/status_answers.hpp"
#include "api/wifi_codec.hpp"
#include "api/wifi_constants.hpp"

namespace api {

namespace {

using boot::HttpStatus;
using commands::CommandId;

/// The answer of a failed scan.
// uses-cert: stamp GOLD 56FC-F29C-F0CE-C971
boot::HttpResponse scanFailure(PortFailure failure)
{
    if (failure == PortFailure::Busy) {
        return portFailureResponse(PortDomain::System, failure);
    }
    return {HttpStatus::InternalError, errorAnswer(tokens::kScanFailed)};
}

}  // namespace

// uses-cert: stamp GOLD 18DD-884C-C080-9150
boot::HttpResponse WifiProvisionEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, CommandId::WifiSet};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    const auto credentials = parseWifiProvision(request.body);
    if (!credentials) {
        return {HttpStatus::BadRequest, errorAnswer(wifiProvisionErrorToken(
                                            credentials.error()))};
    }
    return storeAndAnswer(*credentials);
}

// uses-cert: stamp GOLD 4CD0-F95A-1749-4334
boot::HttpResponse WifiProvisionEndpoint::storeAndAnswer(
    const boot::WifiCredentials& credentials)
{
    const auto stored = port_.store(credentials);
    if (!stored) {
        return portFailureResponse(PortDomain::System, stored.error());
    }
    return okResponse(serializeRebootAnswer(tokens::kSaved, kNoRestart));
}

// uses-cert: stamp GOLD D5E6-E9C4-AC8D-5F30
boot::HttpResponse WifiResetEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, CommandId::WifiForget};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    const auto forgotten = port_.forget();
    if (!forgotten) {
        return portFailureResponse(PortDomain::System, forgotten.error());
    }
    return okResponse(serializeRebootAnswer(tokens::kReset, kNoRestart));
}

// uses-cert: stamp GOLD 0C57-8A31-47D3-C6E0
std::optional<boot::HttpResponse> WifiScanEndpoint::refusal(
    const boot::HttpRequest& request) const
{
    const Route route{boot::HttpMethod::Post, CommandId::NetworkRead};
    return refusalOf(request, route, gate_);
}

// uses-cert: stamp GOLD 05FD-B0C6-08FC-4663
boot::HttpResponse WifiScanEndpoint::complete(
    const boot::HttpRequest& /*request*/)
{
    const auto report = port_.scan(kWifiScanDeadline);
    if (!report) {
        return scanFailure(report.error());
    }
    return okResponse(serializeWifiScan(*report));
}

}  // namespace api
