// uses-cert: stamp-file GOLD 8DDE-78DD-1BAE-C574
/// @file
/// The Wi-Fi routes: gate, one port call, answer.

#include "api/wifi_endpoints.hpp"

#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/status_answers.hpp"
#include "api/wifi_codec.hpp"

namespace api {

namespace {

using boot::HttpStatus;
using commands::CommandId;

/// Asks the restart of a stored change and answers it.
// uses-cert: stamp GOLD 6C31-88BF-3FF3-32DF
boot::HttpResponse restartingAnswer(IRestartScheduler& restart,
                                    std::string_view status)
{
    const auto scheduled = restart.restartAfter(kRebootDelay);
    if (!scheduled) {
        return portFailureResponse(PortDomain::System, scheduled.error());
    }
    return okResponse(serializeRebootAnswer(status, kRebootDelay));
}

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

// uses-cert: stamp GOLD 02A0-A07C-FDE5-82FB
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
    return storeAndRestart(*credentials);
}

// uses-cert: stamp GOLD DEBC-5278-3C47-C787
boot::HttpResponse WifiProvisionEndpoint::storeAndRestart(
    const boot::WifiCredentials& credentials)
{
    const auto stored = port_.store(credentials);
    if (!stored) {
        return portFailureResponse(PortDomain::System, stored.error());
    }
    return restartingAnswer(restart_, tokens::kSaved);
}

// uses-cert: stamp GOLD 9E16-73C5-4B02-7CDE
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
    return restartingAnswer(restart_, tokens::kReset);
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
